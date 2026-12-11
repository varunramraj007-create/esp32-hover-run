/* sonar.h - HC-SR04 distance sensor, measured in the background. */
#ifndef SONAR_H
#define SONAR_H

#include <stdint.h>
#include "esp_err.h"

esp_err_t sonar_init(void);
/* Latest distance (-1 = no echo); *fresh is 1 once per new measurement. */
void sonar_latest(int16_t *mm, uint8_t *fresh);
uint32_t sonar_take_count(void);   /* echoes (not timeouts) since the last call, for the log */

#endif /* SONAR_H */
