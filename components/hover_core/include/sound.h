/* sound.h - short buzzer effects played by a sequencer that never blocks,
 * plus an optional engine hum that plays whenever no effect is.
 *
 * sound_tick() runs once per 60 Hz tick and calls the platform's tone
 * function only when the frequency changes (0 = silence). */
#ifndef SOUND_H
#define SOUND_H

#include <stdint.h>

typedef enum {
    SFX_NONE, SFX_BOOT, SFX_MOVE, SFX_SELECT, SFX_SHIELD, SFX_READY,
    SFX_BATTERY, SFX_SMASH, SFX_CRASH, SFX_BEST, SFX_BEEP, SFX_GO, SFX_COUNT
} sfx_t;

typedef void (*tone_fn)(void *ctx, uint16_t freq_hz);

struct note { uint16_t freq_hz; uint8_t ticks; };   /* ticks == 0 ends a sequence */

typedef struct {
    const struct note *seq;   /* NULL when no effect is playing */
    uint8_t idx;
    uint16_t left;
    uint8_t muted;
    uint16_t hum_hz;          /* 0 = no hum */
    uint16_t cur_freq;
} sound_t;

void sound_init(sound_t *s);
void sound_play(sound_t *s, sfx_t sfx);          /* replaces whatever is playing */
void sound_tick(sound_t *s, tone_fn tone, void *ctx);
void sound_set_muted(sound_t *s, int muted);
void sound_set_hum(sound_t *s, uint16_t hz);

int sound_length(sfx_t sfx);       /* total ticks */
int sound_note_count(sfx_t sfx);

/* The one effect to play for a tick's run events (most important wins). */
sfx_t sound_events_to_sfx(uint16_t run_events);

#endif /* SOUND_H */
