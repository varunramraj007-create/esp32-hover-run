/* autopilot.h - a pretend hand: produces the sonar readings a careful
 * player would, with the sensor's lag, cadence and jitter. Drives the
 * demo, the laptop previews and the fairness proof. */
#ifndef AUTOPILOT_H
#define AUTOPILOT_H

#include <stdint.h>
#include "hand.h"
#include "rng.h"
#include "run.h"
#include "sense.h"

#define AUTOPILOT_DELAY 3        /* ticks between deciding and the reading */

typedef struct {
    rng_t rng;
    int16_t queue[AUTOPILOT_DELAY + 1];
    uint8_t head;
    uint8_t phase;               /* a reading every second tick */
    int16_t last_mm;
} autopilot_t;

void autopilot_init(autopilot_t *a, uint32_t seed);
void autopilot_sense(autopilot_t *a, const run_t *r, calib_t c, sense_t *out);
int autopilot_mm_for_y(fx_t drone_top, calib_t c);   /* inverse of hand_target_y */

#endif /* AUTOPILOT_H */
