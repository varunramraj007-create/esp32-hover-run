/* hand.c - median-of-3 hand filter, presence and calibration mapping. */
#include "hand.h"
#include "tuning.h"

#define BOTTOM_PX (PLAY_TOP + PLAY_H - DRONE_H)

int calib_valid(calib_t c)
{
    return c.near_mm >= HAND_MIN_MM && c.far_mm <= HAND_MAX_MM &&
           c.far_mm - c.near_mm >= CAL_MIN_SPAN;
}

calib_t calib_or_default(calib_t c)
{
    if (calib_valid(c))
        return c;
    return (calib_t){ CAL_NEAR_MM, CAL_FAR_MM };
}

void hand_init(hand_t *h)
{
    *h = (hand_t){ .lost = HAND_LOST_TICKS };
}

static int valid_mm(const sense_t *s)
{
    return s->fresh && s->dist_mm >= HAND_MIN_MM && s->dist_mm <= HAND_MAX_MM;
}

void hand_update(hand_t *h, const sense_t *s)
{
    if (valid_mm(s)) {
        if (h->count == 3) {
            h->recent[0] = h->recent[1];
            h->recent[1] = h->recent[2];
            h->count = 2;
        }
        h->recent[h->count++] = s->dist_mm;
        h->lost = 0;
    } else if (h->lost < HAND_LOST_TICKS) {
        h->lost++;
    }
    if (hand_present(h)) {
        h->steady++;
    } else {
        h->steady = 0;
        h->count = 0;          /* a returning hand starts with fresh readings */
    }
}

int hand_present(const hand_t *h)
{
    return h->count > 0 && h->lost < HAND_LOST_TICKS;
}

static int median3(int a, int b, int c)
{
    if (a > b) { int t = a; a = b; b = t; }
    if (b > c) b = c;
    return a > b ? a : b;
}

int hand_mm(const hand_t *h)
{
    if (!hand_present(h))
        return -1;
    if (h->count == 1)
        return h->recent[0];
    if (h->count == 2)
        return (h->recent[0] + h->recent[1]) / 2;
    return median3(h->recent[0], h->recent[1], h->recent[2]);
}

int hand_steady_ticks(const hand_t *h) { return (int)h->steady; }
int hand_lost_ticks(const hand_t *h) { return h->lost; }

fx_t hand_target_y(const hand_t *h, calib_t c)
{
    calib_t k = calib_or_default(c);
    int mm = hand_mm(h);
    if (mm < k.near_mm) mm = k.near_mm;     /* absent (-1) maps to the bottom */
    if (mm > k.far_mm) mm = k.far_mm;
    int32_t range_fx = FX(BOTTOM_PX - PLAY_TOP);
    return FX(BOTTOM_PX) - (fx_t)((int64_t)(mm - k.near_mm) * range_fx / (k.far_mm - k.near_mm));
}
