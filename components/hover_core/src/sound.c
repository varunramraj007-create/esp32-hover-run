/* sound.c - effect tables, the sequencer and the engine hum. */
#include <stddef.h>
#include "run.h"
#include "sound.h"

/* Notes in Hz. A passive buzzer is loudest roughly between 1 and 4 kHz. */
static const struct note BOOT[]    = { {659, 8}, {988, 8}, {1319, 8}, {1976, 16}, {0, 0} };
static const struct note MOVE[]    = { {2349, 2}, {0, 0} };
static const struct note SELECT[]  = { {1568, 3}, {2349, 5}, {0, 0} };
static const struct note SHIELD[]  = { {1047, 3}, {1397, 3}, {1865, 3}, {2489, 6}, {0, 0} };
static const struct note READY[]   = { {2093, 3}, {2794, 5}, {0, 0} };
static const struct note BATTERY[] = { {1760, 3}, {2637, 5}, {0, 0} };
static const struct note SMASH[]   = { {622, 3}, {415, 3}, {311, 6}, {0, 0} };
static const struct note CRASH[]   = { {523, 6}, {392, 6}, {311, 6}, {196, 18}, {0, 0} };
static const struct note BEST[]    = { {1319, 6}, {1568, 6}, {2093, 6}, {2637, 18}, {0, 0} };
static const struct note BEEP[]    = { {1760, 6}, {0, 0} };
static const struct note GO[]      = { {2637, 18}, {0, 0} };

static const struct note *const TABLE[SFX_COUNT] = {
    [SFX_NONE] = NULL,   [SFX_BOOT] = BOOT,       [SFX_MOVE] = MOVE,
    [SFX_SELECT] = SELECT, [SFX_SHIELD] = SHIELD, [SFX_READY] = READY,
    [SFX_BATTERY] = BATTERY, [SFX_SMASH] = SMASH, [SFX_CRASH] = CRASH,
    [SFX_BEST] = BEST,   [SFX_BEEP] = BEEP,       [SFX_GO] = GO,
};

void sound_init(sound_t *s)
{
    *s = (sound_t){ 0 };
}

void sound_play(sound_t *s, sfx_t sfx)
{
    if (sfx <= SFX_NONE || sfx >= SFX_COUNT)
        return;
    s->seq = TABLE[sfx];
    s->idx = 0;
    s->left = s->seq[0].ticks;
}

void sound_tick(sound_t *s, tone_fn tone, void *ctx)
{
    uint16_t f = s->hum_hz;
    if (s->seq) {
        f = s->seq[s->idx].freq_hz;
        if (--s->left == 0) {
            s->idx++;
            if (s->seq[s->idx].ticks == 0)
                s->seq = NULL;
            else
                s->left = s->seq[s->idx].ticks;
        }
    }
    if (s->muted)
        f = 0;
    if (f != s->cur_freq) {
        s->cur_freq = f;
        if (tone)
            tone(ctx, f);
    }
}

void sound_set_muted(sound_t *s, int muted) { s->muted = muted ? 1 : 0; }
void sound_set_hum(sound_t *s, uint16_t hz) { s->hum_hz = hz; }

int sound_length(sfx_t sfx)
{
    int total = 0;
    if (sfx > SFX_NONE && sfx < SFX_COUNT)
        for (const struct note *n = TABLE[sfx]; n->ticks; n++)
            total += n->ticks;
    return total;
}

int sound_note_count(sfx_t sfx)
{
    int count = 0;
    if (sfx > SFX_NONE && sfx < SFX_COUNT)
        for (const struct note *n = TABLE[sfx]; n->ticks; n++)
            count++;
    return count;
}

sfx_t sound_events_to_sfx(uint16_t ev)
{
    if (ev & EV_CRASH)   return SFX_CRASH;
    if (ev & EV_SMASH)   return SFX_SMASH;
    if (ev & EV_SHIELD)  return SFX_SHIELD;
    if (ev & EV_BATTERY) return SFX_BATTERY;
    if (ev & EV_READY)   return SFX_READY;
    return SFX_NONE;
}
