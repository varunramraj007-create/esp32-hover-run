/* motion.h - PIR motion sensor and the BOOT button. */
#ifndef MOTION_H
#define MOTION_H

#include <stdint.h>
#include "esp_err.h"

esp_err_t motion_init(void);
uint8_t motion_read(void);    /* 1 while the PIR sees movement; 0 with no PIR */
uint8_t boot_read(void);      /* 1 while BOOT is held (debounced over two reads) */

#endif /* MOTION_H */
