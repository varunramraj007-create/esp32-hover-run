/* swipe.h - spots a hand passing over the light sensor: a quick dip in
 * brightness that comes back. Slow changes in room light are ignored. */
#ifndef SWIPE_H
#define SWIPE_H

#include <stdint.h>

typedef struct {
    uint32_t base64;      /* room-light baseline x 64 (slow average) */
    uint8_t started;
    uint8_t dipped;       /* inside a dip that may become a swipe */
    uint16_t low_ticks;   /* ticks below the recover level */
    uint16_t high_ago;    /* ticks since light was at the arm level */
    uint16_t cooldown;
} swipe_t;

void swipe_init(swipe_t *s);
int swipe_update(swipe_t *s, uint16_t light);   /* 1 on the tick a swipe ends */
int swipe_baseline(const swipe_t *s);

#endif /* SWIPE_H */
