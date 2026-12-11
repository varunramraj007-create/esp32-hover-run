/* main.c - ESP32 entry point: a fixed 60 Hz game loop on core 1 that reads
 * the sensors, draws at CONFIG_HR_TARGET_FPS, plays sound, and writes the
 * save when it changes. */
#include <inttypes.h>

#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#include "buzzer.h"
#include "display.h"
#include "game.h"
#include "light.h"
#include "motion.h"
#include "sonar.h"
#include "storage.h"

#define TICK_HZ         60
#define TICK_US         (1000000 / TICK_HZ)
#define FRAME_US        (1000000 / CONFIG_HR_TARGET_FPS)
#define MAX_CATCH_UP    4              /* ticks run back-to-back after a stall */
#define STATS_US        (5 * 1000000)
#define GAME_CORE       1
#define GAME_PRIORITY   5
#define GAME_STACK      8192           /* check "stack free" in the log at the bench */

static const char *TAG = "hover";
static game_t s_game;                  /* a few KB: keep it off the task stack */
static uint16_t s_light;               /* last LDR level, for the log */

typedef struct {
    int64_t since;
    uint32_t frames, render_us, wait_us, frame_us;
} stats_t;

static void stats_add(stats_t *st, const display_stats_t *d, int64_t now)
{
    st->frames++;
    st->render_us += d->render_us;
    st->wait_us += d->wait_us;
    st->frame_us += d->frame_us;
    if (now - st->since < STATS_US)
        return;
    uint32_t n = st->frames ? st->frames : 1;
    uint64_t span = (uint64_t)(now - st->since);
    ESP_LOGI(TAG, "fps %" PRIu32 "  frame %.1f ms  draw %.1f ms  spi wait %.1f ms  "
             "sonar %" PRIu32 "/s  hand %d mm  light %u  stack free %u",
             (uint32_t)(st->frames * 1000000ULL / span),
             st->frame_us / 1000.0 / n, st->render_us / 1000.0 / n, st->wait_us / 1000.0 / n,
             (uint32_t)(sonar_take_count() * 1000000ULL / span), hand_mm(&s_game.hand), (unsigned)s_light,
             (unsigned)uxTaskGetStackHighWaterMark(NULL));
    *st = (stats_t){ .since = now };
}

static void read_sensors(sense_t *s)
{
    sonar_latest(&s->dist_mm, &s->fresh);
    s->light = s_light = light_read();
    s->motion = motion_read();
    s->boot = boot_read();
}

static void apply_platform_changes(game_t *g, uint8_t *brightness)
{
    uint8_t pct = game_brightness_pct(g);
    if (pct != *brightness) {
        display_set_brightness(pct);
        *brightness = pct;
    }
    if (g->save_dirty) {
        storage_save(&g->save);        /* logs its own failure; the game goes on */
        g->save_dirty = 0;
    }
}

static void game_task(void *arg)
{
    (void)arg;
    uint8_t brightness = 0;
    stats_t stats = { .since = esp_timer_get_time() };
    int64_t next_tick = esp_timer_get_time();
    int64_t next_frame = next_tick;

    for (;;) {
        int64_t now = esp_timer_get_time();
        int ran = 0;
        while (now >= next_tick && ran < MAX_CATCH_UP) {
            sense_t s;
            read_sensors(&s);
            game_tick(&s_game, &s, buzzer_tone, NULL);
            next_tick += TICK_US;
            ran++;
        }
        if (now - next_tick > MAX_CATCH_UP * TICK_US)
            next_tick = now;           /* too far behind: drop the backlog */
        if (ran)
            apply_platform_changes(&s_game, &brightness);

        if (now >= next_frame) {
            display_stats_t d;
            display_draw_frame(&s_game, &d);
            next_frame += FRAME_US;
            if (now - next_frame > FRAME_US)
                next_frame = now;
            stats_add(&stats, &d, esp_timer_get_time());
        }

        int64_t wake = next_tick < next_frame ? next_tick : next_frame;
        int64_t wait_ms = (wake - esp_timer_get_time()) / 1000;
        vTaskDelay(wait_ms > 0 ? pdMS_TO_TICKS(wait_ms) : 1);   /* always let idle run */
    }
}

void app_main(void)
{
    save_t save;
    ESP_ERROR_CHECK(storage_init());
    storage_load(&save);
    game_init(&s_game, &save, esp_random());

    ESP_ERROR_CHECK(motion_init());
    if (light_init() != ESP_OK)
        ESP_LOGW(TAG, "light sensor unusable: swipes are off, rest your hand to pick");
    ESP_ERROR_CHECK(buzzer_init());
    ESP_ERROR_CHECK(display_init());
    ESP_ERROR_CHECK(sonar_init());

    ESP_LOGI(TAG, "Hover Run: %d Hz logic, %d fps target, sonar every %d ms",
             TICK_HZ, CONFIG_HR_TARGET_FPS, CONFIG_HR_SONAR_PERIOD_MS);
    xTaskCreatePinnedToCore(game_task, "game", GAME_STACK, NULL, GAME_PRIORITY, NULL, GAME_CORE);
}
