/* motion.c - HC-SR501 PIR output and the board's BOOT button (GPIO 0,
 * active low with a pull-up). */
#include "motion.h"

#include "driver/gpio.h"
#include "esp_check.h"
#include "sdkconfig.h"

esp_err_t motion_init(void)
{
#if CONFIG_HR_PIN_PIR >= 0
    static const char *TAG = "motion";
    gpio_config_t pir = {
        .pin_bit_mask = 1ULL << CONFIG_HR_PIN_PIR, .mode = GPIO_MODE_INPUT,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&pir), TAG, "PIR pin");
#endif
    gpio_config_t boot = {
        .pin_bit_mask = 1ULL << CONFIG_HR_PIN_BOOT, .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    return gpio_config(&boot);
}

uint8_t motion_read(void)
{
#if CONFIG_HR_PIN_PIR >= 0
    return (uint8_t)gpio_get_level(CONFIG_HR_PIN_PIR);
#else
    return 0;
#endif
}

uint8_t boot_read(void)
{
    static uint8_t last_raw, stable;
    uint8_t raw = (uint8_t)!gpio_get_level(CONFIG_HR_PIN_BOOT);
    if (raw == last_raw)
        stable = raw;
    last_raw = raw;
    return stable;
}
