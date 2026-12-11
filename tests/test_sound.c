/* test_sound.c - effect tables, sequencer, mute and engine hum. */
#include "test_util.h"
#include "run.h"
#include "sound.h"

static uint16_t g_last;
static int g_calls;

static void tone(void *ctx, uint16_t hz)
{
    (void)ctx;
    g_last = hz;
    g_calls++;
}

static void test_every_effect_has_notes(void)
{
    for (int i = SFX_NONE + 1; i < SFX_COUNT; i++) {
        CHECK(sound_note_count((sfx_t)i) > 0);
        CHECK(sound_length((sfx_t)i) > 0 && sound_length((sfx_t)i) <= 90);
    }
    CHECK_INT(sound_length(SFX_NONE), 0);
}

static void test_play_then_silence(void)
{
    sound_t s;
    sound_init(&s);
    g_calls = 0;
    sound_play(&s, SFX_BATTERY);
    int sounding = 0;
    for (int i = 0; i < 100; i++) {
        sound_tick(&s, tone, 0);
        sounding += g_last != 0;
    }
    CHECK_INT(sounding, sound_length(SFX_BATTERY));
    CHECK_INT(g_last, 0);
    CHECK(g_calls <= sound_note_count(SFX_BATTERY) + 1);
}

static void test_muted_plays_nothing(void)
{
    sound_t s;
    sound_init(&s);
    sound_set_muted(&s, 1);
    sound_set_hum(&s, 220);
    g_last = 0;
    g_calls = 0;
    sound_play(&s, SFX_CRASH);
    for (int i = 0; i < 100; i++)
        sound_tick(&s, tone, 0);
    CHECK_INT(g_calls, 0);
}

static void test_hum_between_effects(void)
{
    sound_t s;
    sound_init(&s);
    sound_set_hum(&s, 220);
    sound_tick(&s, tone, 0);
    CHECK_INT(g_last, 220);
    sound_play(&s, SFX_SHIELD);
    sound_tick(&s, tone, 0);
    CHECK(g_last != 220 && g_last != 0);
    for (int i = 0; i < sound_length(SFX_SHIELD); i++)
        sound_tick(&s, tone, 0);
    CHECK_INT(g_last, 220);                 /* hum comes back */
    sound_set_hum(&s, 0);
    sound_tick(&s, tone, 0);
    CHECK_INT(g_last, 0);
}

static void test_event_priority(void)
{
    CHECK_INT(sound_events_to_sfx(EV_CRASH | EV_BATTERY), SFX_CRASH);
    CHECK_INT(sound_events_to_sfx(EV_SMASH | EV_BATTERY), SFX_SMASH);
    CHECK_INT(sound_events_to_sfx(EV_SHIELD), SFX_SHIELD);
    CHECK_INT(sound_events_to_sfx(EV_BATTERY | EV_READY), SFX_BATTERY);
    CHECK_INT(sound_events_to_sfx(EV_READY), SFX_READY);
    CHECK_INT(sound_events_to_sfx(0), SFX_NONE);
}

int main(void)
{
    test_every_effect_has_notes();
    test_play_then_silence();
    test_muted_plays_nothing();
    test_hum_between_effects();
    test_event_priority();
    return TEST_REPORT("test_sound");
}
