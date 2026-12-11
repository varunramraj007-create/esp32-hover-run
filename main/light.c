/* light.c - reads the LDR divider with the ADC1 one-shot driver. ADC1 only:
 * ADC2 is unusable while Wi-Fi runs and is not needed here. */
#include "light.h"

#include "esp_adc/adc_oneshot.h"
#include "esp_check.h"
#include "sdkconfig.h"

#define NO_LDR_LEVEL 3000

static adc_oneshot_unit_handle_t s_adc;
static adc_channel_t s_channel;
static uint16_t s_last = NO_LDR_LEVEL;

esp_err_t light_init(void)
{
#if CONFIG_HR_PIN_LDR >= 0
    static const char *TAG = "light";
    adc_unit_t unit;
    ESP_RETURN_ON_ERROR(adc_oneshot_io_to_channel(CONFIG_HR_PIN_LDR, &unit, &s_channel),
                        TAG, "LDR pin %d is not an ADC pin", CONFIG_HR_PIN_LDR);
    ESP_RETURN_ON_FALSE(unit == ADC_UNIT_1, ESP_ERR_INVALID_ARG, TAG,
                        "LDR pin must be on ADC1 (GPIO 32-39)");
    adc_oneshot_unit_init_cfg_t unit_cfg = { .unit_id = ADC_UNIT_1 };
    ESP_RETURN_ON_ERROR(adc_oneshot_new_unit(&unit_cfg, &s_adc), TAG, "ADC1");
    adc_oneshot_chan_cfg_t chan = { .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12 };
    ESP_RETURN_ON_ERROR(adc_oneshot_config_channel(s_adc, s_channel, &chan), TAG, "channel");
#endif
    return ESP_OK;
}

uint16_t light_read(void)
{
    int raw;
    if (s_adc && adc_oneshot_read(s_adc, s_channel, &raw) == ESP_OK)
        s_last = (uint16_t)raw;
    return s_last;          /* a failed read repeats the last level: never a fake swipe */
}
