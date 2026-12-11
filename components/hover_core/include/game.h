/* game.h - every screen of Hover Run, driven only by sensor values.
 * The platform calls game_tick() 60 times a second. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "autopilot.h"
#include "hand.h"
#include "run.h"
#include "save.h"
#include "sense.h"
#include "sound.h"
#include "swipe.h"

typedef enum {
    SCR_BOOT, SCR_TITLE, SCR_MENU, SCR_CALIBRATE, SCR_SCORES, SCR_SETTINGS,
    SCR_RUN, SCR_PAUSE, SCR_HAND_LOST, SCR_COUNTDOWN, SCR_RESULTS, SCR_DEMO
} screen_t;

enum { MENU_PLAY, MENU_CALIBRATE, MENU_SCORES, MENU_SETTINGS, MENU_BACK, MENU_COUNT };
enum { SET_SOUND, SET_HUM, SET_BRIGHT, SET_BACK, SET_COUNT };
enum { PAUSE_RESUME, PAUSE_QUIT, PAUSE_COUNT };
enum { CAL_LOW, CAL_HIGH, CAL_SAVED, CAL_RETRY };

typedef struct {
    screen_t scr;
    uint32_t scr_ticks;     /* ticks on the current screen */
    int8_t cursor;
    uint16_t dwell;         /* ticks the hand has rested on the cursor item */
    uint8_t armed;          /* dwell may select (see game_menus.c) */
    hand_t hand;
    swipe_t swipe;
    run_t run;
    autopilot_t pilot;      /* demo */
    hand_t demo_hand;
    sound_t sound;
    save_t save;
    uint8_t save_dirty;     /* the platform writes save and clears this */
    uint32_t idle_ticks;
    rng_t seeds;
    int8_t last_rank;       /* place in the top five of the last run, -1 none */
    uint8_t new_best;
    uint8_t away;           /* results: the hand has left since the run ended */
    uint8_t cal_step;
    uint16_t cal_hold;
    int16_t cal_ref, cal_near;
    int16_t cal_start;      /* hand mm when LOW began (-1 = none): LOW must move away first */
    uint8_t boot_prev;
    uint32_t up_ticks;      /* ticks the hand has been up (menus sense) */
    uint16_t timer;         /* demo: ticks since the demo drone crashed */
} game_t;

void game_init(game_t *g, const save_t *loaded, uint32_t seed);
void game_tick(game_t *g, const sense_t *s, tone_fn tone, void *ctx);
void game_start_run(game_t *g);
uint8_t game_brightness_pct(const game_t *g);
/* Item under the hand for a list of n items (top item = hand high), -1 if no hand. */
int game_menu_item_at(const game_t *g, int n_items);

#endif /* GAME_H */
