/* hover_api.c - the game as a shared library (libhover.so) for the laptop
 * window in hover.py. The Python side simulates the sensors and calls
 * hv_tick 60 times a second; frames come back as PPM images. */
#include <stdio.h>
#include <string.h>
#include "draw.h"
#include "game.h"
#include "render.h"

#define PPM_HEADER "P6\n240 240\n255\n"
#define STRIP      24

static game_t g_game;
static char g_save_path[512];

static void load_save(save_t *s)
{
    uint8_t buf[SAVE_BYTES];
    FILE *f = g_save_path[0] ? fopen(g_save_path, "rb") : NULL;
    size_t n = f ? fread(buf, 1, sizeof buf, f) : 0;
    if (f)
        fclose(f);
    save_decode(n ? buf : NULL, n, s);
}

static void write_save(const save_t *s)
{
    uint8_t buf[SAVE_BYTES];
    save_encode(s, buf);
    FILE *f = g_save_path[0] ? fopen(g_save_path, "wb") : NULL;
    if (!f)
        return;
    if (fwrite(buf, 1, sizeof buf, f) != sizeof buf)
        fprintf(stderr, "hover: could not write %s\n", g_save_path);
    fclose(f);
}

int hv_init(const char *save_path, uint32_t seed)
{
    save_t s;
    snprintf(g_save_path, sizeof g_save_path, "%s", save_path ? save_path : "");
    load_save(&s);
    game_init(&g_game, &s, seed);
    return 0;
}

void hv_tick(int dist_mm, int fresh, int light, int motion, int boot)
{
    sense_t s = { (int16_t)dist_mm, (uint8_t)(fresh != 0), (uint16_t)light,
                  (uint8_t)(motion != 0), (uint8_t)(boot != 0) };
    game_tick(&g_game, &s, NULL, NULL);
    if (g_game.save_dirty) {
        write_save(&g_game.save);
        g_game.save_dirty = 0;
    }
}

int hv_brightness(void) { return game_brightness_pct(&g_game); }
int hv_screen(void) { return (int)g_game.scr; }

/* 240x240 binary PPM, dimmed like the backlight would; returns its length. */
int hv_frame_ppm(uint8_t *out)
{
    static uint16_t strip[SCREEN_W * STRIP];
    int pct = 30 + hv_brightness() * 70 / 100;
    size_t head = strlen(PPM_HEADER);
    memcpy(out, PPM_HEADER, head);
    uint8_t *p = out + head;
    for (int y = 0; y < SCREEN_H; y += STRIP) {
        render_strip(&g_game, y, STRIP, strip);
        for (int i = 0; i < SCREEN_W * STRIP; i++) {
            uint16_t v = strip[i];
            *p++ = (uint8_t)(((v >> 11) & 31) * 255 / 31 * pct / 100);
            *p++ = (uint8_t)(((v >> 5) & 63) * 255 / 63 * pct / 100);
            *p++ = (uint8_t)((v & 31) * 255 / 31 * pct / 100);
        }
    }
    return (int)(p - out);
}
