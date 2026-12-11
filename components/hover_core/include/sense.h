/* sense.h - raw sensor values handed to the game core every tick. */
#ifndef SENSE_H
#define SENSE_H

#include <stdint.h>

typedef struct {
    int16_t dist_mm;    /* latest sonar distance, -1 = no echo */
    uint8_t fresh;      /* 1 on the tick a new sonar reading arrived */
    uint16_t light;     /* raw LDR level 0..4095 (brighter = higher) */
    uint8_t motion;     /* PIR output */
    uint8_t boot;       /* BOOT button held */
} sense_t;

#endif /* SENSE_H */
