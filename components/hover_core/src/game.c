/* game.c - boot, title, the run and its pauses, results and the demo. */
#include <string.h>
#include "game_internal.h"
#include "tuning.h"

#define HUM_BASE_HZ  150
#define HUM_PX_HZ    2      /* per pixel above the lowest drone position */
#define DEMO_PCT     10

static int hand_up(const game_t *g)
{
    return hand_present(&g->hand) && hand_lost_ticks(&g->hand) < AWAY_TICKS;
}

void game_go(game_t *g, screen_t scr)
{
    g->scr = scr;
    g->scr_ticks = 0;
    g->cursor = 0;
    g->dwell = 0;
    g->armed = !hand_up(g);
    g->idle_ticks = 0;
    g->away = 0;
    g->cal_step = CAL_LOW;
    g->cal_hold = 0;
    g->cal_start = (int16_t)(hand_up(g) ? hand_mm(&g->hand) : -1);
}

void game_play(game_t *g, sfx_t sfx)
{
    if (g->scr != SCR_DEMO)
        sound_play(&g->sound, sfx);
}

void game_init(game_t *g, const save_t *loaded, uint32_t seed)
{
    memset(g, 0, sizeof *g);
    if (loaded)
        g->save = *loaded;
    else
        save_defaults(&g->save);
    g->save.calib = calib_or_default(g->save.calib);
    hand_init(&g->hand);
    swipe_init(&g->swipe);
    sound_init(&g->sound);
    sound_set_muted(&g->sound, !g->save.sound_on);
    rng_seed(&g->seeds, seed);
    run_init(&g->run, seed);
    g->last_rank = -1;
    game_go(g, SCR_BOOT);
    game_play(g, SFX_BOOT);
}

static void countdown(game_t *g)
{
    game_go(g, SCR_COUNTDOWN);
    game_play(g, SFX_BEEP);
}

static void pause(game_t *g) { game_go_list(g, SCR_PAUSE, PAUSE_COUNT); }

/* Every run starts with the 3-2-1, so the player can line the drone up. */
void game_start_run(game_t *g)
{
    run_init(&g->run, rng_next(&g->seeds));
    countdown(g);
}

void game_end_run(game_t *g)
{
    uint32_t score = run_score(&g->run), old_best = g->save.best;
    g->last_rank = (int8_t)save_record(&g->save, score);
    g->new_best = score > old_best;
    if (g->last_rank >= 0 || g->new_best)
        g->save_dirty = 1;
    game_go(g, SCR_RESULTS);
}

static void start_demo(game_t *g)
{
    run_init(&g->run, rng_next(&g->seeds));
    autopilot_init(&g->pilot, rng_next(&g->seeds));
    hand_init(&g->demo_hand);
    g->timer = 0;
    game_go(g, SCR_DEMO);
}

int game_idle_check(game_t *g, const input_t *in)
{
    if (in->up || in->swiped || in->boot || in->motion)
        g->idle_ticks = 0;
    else if (++g->idle_ticks >= DEMO_IDLE) {
        start_demo(g);
        return 1;
    }
    return 0;
}

static void title_tick(game_t *g, const input_t *in)
{
    if (game_idle_check(g, in))
        return;
    if (!in->up)
        g->armed = 1;
    if (in->swiped || in->boot)
        game_go_list(g, SCR_MENU, MENU_COUNT);
    else if (g->armed && g->up_ticks >= TITLE_HOLD)
        game_start_run(g);
}

static void run_tick(game_t *g, const input_t *in)
{
    if (in->boot) {
        pause(g);
        return;
    }
    if (!hand_present(&g->hand)) {
        game_go(g, SCR_HAND_LOST);
        return;
    }
    uint16_t ev = run_step(&g->run, hand_target_y(&g->hand, g->save.calib), in->swiped);
    game_play(g, sound_events_to_sfx(ev));
    if (ev & EV_CRASH)
        game_end_run(g);
}

static void hand_lost_tick(game_t *g, const input_t *in)
{
    if (in->boot)
        pause(g);
    else if (hand_present(&g->hand) && g->up_ticks >= HAND_BACK_TICKS)
        countdown(g);
    else if (g->scr_ticks >= HAND_GONE_QUIT)
        game_end_run(g);
}

static void countdown_tick(game_t *g, const input_t *in)
{
    if (in->boot) {
        pause(g);
        return;
    }
    if (!hand_present(&g->hand)) {
        game_go(g, SCR_HAND_LOST);
        return;
    }
    run_hover(&g->run, hand_target_y(&g->hand, g->save.calib));
    if (g->scr_ticks >= COUNTDOWN_TICKS) {
        game_go(g, SCR_RUN);
        game_play(g, SFX_GO);
    } else if (g->scr_ticks % (COUNTDOWN_TICKS / 3) == 0) {
        game_play(g, SFX_BEEP);
    }
}

static void pause_tick(game_t *g, const input_t *in)
{
    if (in->boot) {
        countdown(g);
        return;
    }
    int pick = game_menu_update(g, in, PAUSE_COUNT);
    if (pick == PAUSE_RESUME)
        countdown(g);
    else if (pick == PAUSE_QUIT)
        game_end_run(g);
}

static void results_tick(game_t *g, const input_t *in)
{
    if (g->scr_ticks == CRASH_SHOW_TICKS && g->new_best)
        game_play(g, SFX_BEST);
    if (hand_lost_ticks(&g->hand) >= AWAY_TICKS)
        g->away = 1;
    if (g->scr_ticks >= RESULTS_TIMEOUT) {
        game_go(g, SCR_TITLE);
    } else if (g->scr_ticks >= RESULTS_MIN &&
               (in->swiped || in->boot || (g->away && in->up))) {
        int returning = !in->swiped && !in->boot;
        game_go(g, SCR_TITLE);
        g->armed = (uint8_t)(g->armed || returning);   /* keep holding to play again */
    }
}

static void demo_tick(game_t *g, const input_t *in)
{
    if (in->motion || in->up || in->boot || in->swiped) {
        game_go(g, SCR_TITLE);
        g->armed = 1;              /* a hand that woke the demo may hold to play */
        return;
    }
    if (g->run.crashed) {
        if (++g->timer >= RESULTS_MIN)
            start_demo(g);
        return;
    }
    sense_t fake;
    autopilot_sense(&g->pilot, &g->run, g->save.calib, &fake);
    hand_update(&g->demo_hand, &fake);
    run_step(&g->run, hand_target_y(&g->demo_hand, g->save.calib), 0);
}

static void dispatch(game_t *g, const input_t *in)
{
    switch (g->scr) {
    case SCR_BOOT:
        if (g->scr_ticks >= BOOT_TICKS)
            game_go(g, SCR_TITLE);
        break;
    case SCR_TITLE:      title_tick(g, in); break;
    case SCR_MENU:       game_menu_tick(g, in); break;
    case SCR_CALIBRATE:  game_calibrate_tick(g, in); break;
    case SCR_SCORES:     game_scores_tick(g, in); break;
    case SCR_SETTINGS:   game_settings_tick(g, in); break;
    case SCR_RUN:        run_tick(g, in); break;
    case SCR_PAUSE:      pause_tick(g, in); break;
    case SCR_HAND_LOST:  hand_lost_tick(g, in); break;
    case SCR_COUNTDOWN:  countdown_tick(g, in); break;
    case SCR_RESULTS:    results_tick(g, in); break;
    case SCR_DEMO:       demo_tick(g, in); break;
    }
}

void game_tick(game_t *g, const sense_t *s, tone_fn tone, void *ctx)
{
    hand_update(&g->hand, s);
    input_t in = {
        .swiped = (uint8_t)swipe_update(&g->swipe, s->light),
        .boot = (uint8_t)(s->boot && !g->boot_prev),
        .motion = s->motion,
        .up = (uint8_t)hand_up(g),
    };
    g->boot_prev = s->boot;
    g->up_ticks = in.up ? g->up_ticks + 1 : 0;
    g->scr_ticks++;
    dispatch(g, &in);
    uint16_t hum = 0;
    if (g->scr == SCR_RUN && g->save.hum_on)       /* pitch follows the drone's height */
        hum = (uint16_t)(HUM_BASE_HZ +
                         (PLAY_TOP + PLAY_H - DRONE_H - FX_TO_PX(g->run.y)) * HUM_PX_HZ);
    sound_set_hum(&g->sound, hum);
    sound_tick(&g->sound, tone, ctx);
}

uint8_t game_brightness_pct(const game_t *g)
{
    if (g->scr == SCR_DEMO)
        return DEMO_PCT;
    return (uint8_t)(20 * (g->save.brightness + 1));
}
