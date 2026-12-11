/* sonar.c - HC-SR04 driver.
 *
 * An esp_timer pings every CONFIG_HR_SONAR_PERIOD_MS with a 10 us TRIG
 * pulse. A GPIO interrupt on both ECHO edges timestamps the pulse with
 * esp_timer_get_time(); its width is the round trip of the sound. A ping
 * that gets no falling edge before the next one, or a pulse longer than
 * ECHO_TIMEOUT_US, reports "no echo". The game core decides which
 * distances count as a hand. */
#include "sonar.h"

#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "sdkconfig.h"

#define TRIG_US          10
#define ECHO_TIMEOUT_US  25000
#define US_TO_MM(us)     ((us) * 343 / 2000)     /* 343 m/s, there and back */

static const char *TAG = "sonar";
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static int64_t s_rise;            /* time of the rising edge, 0 = none yet */
static uint8_t s_open;            /* a ping is waiting for its echo */
static int16_t s_mm = -1;
static uint8_t s_fresh;
static uint32_t s_echoes;         /* real echoes only, for the log */

static void IRAM_ATTR publish(int16_t mm)
{
    s_mm = mm;
    s_fresh = 1;
    if (mm >= 0)
        s_echoes++;               /* timeouts don't count: an unwired sensor logs 0/s */
}

static void IRAM_ATTR on_echo(void *arg)
{
    (void)arg;
    int64_t now = esp_timer_get_time();
    int high = gpio_get_level(CONFIG_HR_PIN_ECHO);
    portENTER_CRITICAL_ISR(&s_lock);
    if (high && s_open) {
        s_rise = now;
    } else if (!high && s_open && s_rise) {
        int64_t width = now - s_rise;
        publish(width > ECHO_TIMEOUT_US ? -1 : (int16_t)US_TO_MM(width));
        s_open = 0;
        s_rise = 0;
    }
    portEXIT_CRITICAL_ISR(&s_lock);
}

static void on_ping(void *arg)
{
    (void)arg;
    portENTER_CRITICAL(&s_lock);
    if (s_open)
        publish(-1);              /* the last ping never came back */
    s_open = 1;
    s_rise = 0;
    portEXIT_CRITICAL(&s_lock);
    gpio_set_level(CONFIG_HR_PIN_TRIG, 1);
    esp_rom_delay_us(TRIG_US);
    gpio_set_level(CONFIG_HR_PIN_TRIG, 0);
}

esp_err_t sonar_init(void)
{
    gpio_config_t trig = {
        .pin_bit_mask = 1ULL << CONFIG_HR_PIN_TRIG, .mode = GPIO_MODE_OUTPUT,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&trig), TAG, "TRIG pin");
    gpio_set_level(CONFIG_HR_PIN_TRIG, 0);
    gpio_config_t echo = {
        .pin_bit_mask = 1ULL << CONFIG_HR_PIN_ECHO, .mode = GPIO_MODE_INPUT,
        .intr_type = GPIO_INTR_ANYEDGE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&echo), TAG, "ECHO pin");
    esp_err_t err = gpio_install_isr_service(0);
    ESP_RETURN_ON_FALSE(err == ESP_OK || err == ESP_ERR_INVALID_STATE, err, TAG, "isr service");
    ESP_RETURN_ON_ERROR(gpio_isr_handler_add(CONFIG_HR_PIN_ECHO, on_echo, NULL), TAG, "ECHO isr");
    const esp_timer_create_args_t args = { .callback = on_ping, .name = "sonar" };
    esp_timer_handle_t timer;
    ESP_RETURN_ON_ERROR(esp_timer_create(&args, &timer), TAG, "timer");
    return esp_timer_start_periodic(timer, CONFIG_HR_SONAR_PERIOD_MS * 1000ULL);
}

void sonar_latest(int16_t *mm, uint8_t *fresh)
{
    portENTER_CRITICAL(&s_lock);
    *mm = s_mm;
    *fresh = s_fresh;
    s_fresh = 0;
    portEXIT_CRITICAL(&s_lock);
}

uint32_t sonar_take_count(void)
{
    portENTER_CRITICAL(&s_lock);
    uint32_t n = s_echoes;
    s_echoes = 0;
    portEXIT_CRITICAL(&s_lock);
    return n;
}
