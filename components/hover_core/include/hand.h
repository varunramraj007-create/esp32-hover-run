/* hand.h - turns sonar readings into a steady hand height and a target
 * height for the drone. */
#ifndef HAND_H
#define HAND_H

#include <stdint.h>
#include "fx.h"
#include "sense.h"

typedef struct { int16_t near_mm, far_mm; } calib_t;

int calib_valid(calib_t c);              /* in range and >= CAL_MIN_SPAN apart */
calib_t calib_or_default(calib_t c);     /* c if valid, else 50 / 350 mm */

typedef struct {
    int16_t recent[3];   /* last valid readings, newest last */
    uint8_t count;
    uint16_t lost;       /* ticks since the last valid reading */
    uint32_t steady;     /* ticks the hand has been continuously present */
} hand_t;

void hand_init(hand_t *h);
void hand_update(hand_t *h, const sense_t *s);
int hand_present(const hand_t *h);
int hand_mm(const hand_t *h);            /* median of the last 3, -1 if absent */
int hand_steady_ticks(const hand_t *h);
int hand_lost_ticks(const hand_t *h);
/* near -> drone at the bottom, far -> top; clamped; fx screen y. */
fx_t hand_target_y(const hand_t *h, calib_t c);

#endif /* HAND_H */
