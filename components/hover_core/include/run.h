/* run.h - one flight through the cave: drone steering, scrolling,
 * collisions, shield, batteries and score. */
#ifndef RUN_H
#define RUN_H

#include <stdint.h>
#include "cave.h"
#include "fx.h"

enum {
    EV_BATTERY = 1,
    EV_SHIELD  = 2,     /* shield switched on */
    EV_READY   = 4,     /* shield recharged */
    EV_CRASH   = 8,
    EV_SMASH   = 16,    /* shield destroyed an obstacle */
};

typedef struct {
    cave_t cave;
    fx_t scroll;          /* world x of the screen's left edge */
    fx_t y, vy;           /* drone top, screen y */
    uint16_t shield;      /* ticks of shield left */
    uint16_t recharge;    /* ticks until the shield can be used again */
    uint16_t batteries;
    uint32_t tick;
    uint8_t crashed;
} run_t;

void run_init(run_t *r, uint32_t seed);
uint16_t run_step(run_t *r, fx_t target_y, int shield_pressed);
/* Countdown: the drone follows the hand; no scrolling, collisions or shield. */
void run_hover(run_t *r, fx_t target_y);
int run_metres(const run_t *r);
uint32_t run_score(const run_t *r);
fx_t run_speed(const run_t *r);
int run_drone_col(const run_t *r);   /* cave column under the drone's centre */

#endif /* RUN_H */
