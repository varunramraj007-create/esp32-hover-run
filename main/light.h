/* light.h - LDR brightness on an ADC1 pin (for the swipe gesture). */
#ifndef LIGHT_H
#define LIGHT_H

#include <stdint.h>
#include "esp_err.h"

esp_err_t light_init(void);
uint16_t light_read(void);    /* 0-4095, brighter = higher; steady 3000 with no LDR */

#endif /* LIGHT_H */
