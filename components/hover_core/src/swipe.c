/* swipe.c - LDR swipe detector.
 *
 * The baseline follows room light slowly (1/64 per tick) and holds still
 * while the light is below the recover level, so a hand's shadow doesn't
 * drag it down. A swipe is a drop from the arm level to below the drop
 * level within SWIPE_FAST ticks that comes back above the recover level
 * within SWIPE_RECOVER_MAX ticks. Staying dark longer (a lamp switched
 * off) is not a swipe: the baseline jumps to the new level instead. */
#include "swipe.h"
#include "tuning.h"

void swipe_init(swipe_t *s)
{
    *s = (swipe_t){ .high_ago = 0xFFFF };
}

int swipe_baseline(const swipe_t *s)
{
    return (int)(s->base64 / 64);
}

static int below_pct(uint16_t light, int base, int pct)
{
    return (int32_t)light * 100 < (int32_t)base * pct;
}

static void track_baseline(swipe_t *s, uint16_t light, int low)
{
    if (!low) {
        s->low_ticks = 0;
        s->base64 = s->base64 - s->base64 / 64 + light;
        return;
    }
    if (++s->low_ticks > SWIPE_RECOVER_MAX) {      /* the room got darker */
        s->base64 = (uint32_t)light * 64;
        s->low_ticks = 0;
        s->dipped = 0;
    }
}

int swipe_update(swipe_t *s, uint16_t light)
{
    if (!s->started) {
        s->base64 = (uint32_t)light * 64;
        s->started = 1;
    }
    int base = swipe_baseline(s);
    int low = below_pct(light, base, SWIPE_RECOVER_PCT);
    int fired = 0;

    if (!below_pct(light, base, SWIPE_ARM_PCT))
        s->high_ago = 0;
    else if (s->high_ago < 0xFFFF)
        s->high_ago++;

    if (s->dipped) {
        if (!low) {
            fired = 1;
            s->dipped = 0;
            s->cooldown = SWIPE_COOLDOWN;
        }
    } else if (s->cooldown == 0 && base >= SWIPE_MIN_BASE &&
               s->high_ago <= SWIPE_FAST &&
               below_pct(light, base, SWIPE_DROP_PCT)) {
        s->dipped = 1;
    }
    if (s->cooldown > 0 && !fired)
        s->cooldown--;
    track_baseline(s, light, low);
    return fired;
}
