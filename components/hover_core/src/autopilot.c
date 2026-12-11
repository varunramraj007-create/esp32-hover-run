/* autopilot.c - a pretend hand that follows the cave's safe path through
 * the same sensor path a real hand takes: decided now, read by the sonar
 * AUTOPILOT_DELAY ticks later, one reading every second tick, +-4 mm. */
#include "autopilot.h"

#define LOOKAHEAD_TICKS 6
#define JITTER_MM       4
#define ROOM_LIGHT      3000
#define PLAY_BOTTOM_TOP (PLAY_TOP + PLAY_H - DRONE_H)   /* lowest drone top */
#define QLEN            (AUTOPILOT_DELAY + 1)

void autopilot_init(autopilot_t *a, uint32_t seed)
{
    *a = (autopilot_t){ 0 };
    rng_seed(&a->rng, seed);
    a->last_mm = -1;
}

int autopilot_mm_for_y(fx_t drone_top, calib_t c)
{
    calib_t k = calib_or_default(c);
    fx_t below_top = FX(PLAY_BOTTOM_TOP) - drone_top;
    fx_t range = FX(PLAY_BOTTOM_TOP - PLAY_TOP);
    return k.near_mm + (int)((below_top * (k.far_mm - k.near_mm) + range / 2) / range);
}

static int desired_mm(autopilot_t *a, const run_t *r, calib_t c)
{
    int32_t ahead = (int32_t)(run_speed(r) * LOOKAHEAD_TICKS / FX_ONE);
    const column_t *k = cave_col(&r->cave, run_drone_col(r) + ahead / COL_W);
    if (!k)
        k = cave_col(&r->cave, run_drone_col(r));
    int mm = autopilot_mm_for_y(FX(k->path - DRONE_H / 2), c);
    return mm + rng_range(&a->rng, -JITTER_MM, JITTER_MM);
}

void autopilot_sense(autopilot_t *a, const run_t *r, calib_t c, sense_t *out)
{
    int mm = desired_mm(a, r, c);
    if (a->last_mm < 0)                         /* first call: hand already up */
        for (int i = 0; i < QLEN; i++)
            a->queue[i] = (int16_t)mm;
    a->queue[a->head] = (int16_t)mm;
    a->head = (uint8_t)((a->head + 1) % QLEN);
    a->phase ^= 1;
    if (a->phase || a->last_mm < 0)
        a->last_mm = a->queue[a->head];          /* the oldest = DELAY ticks ago */
    *out = (sense_t){ a->last_mm, a->phase, ROOM_LIGHT, 0, 0 };
}
