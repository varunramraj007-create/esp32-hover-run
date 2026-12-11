/* game_internal.h - helpers shared by game.c and game_menus.c. */
#ifndef GAME_INTERNAL_H
#define GAME_INTERNAL_H

#include "game.h"

typedef struct {
    uint8_t swiped;   /* a swipe finished this tick */
    uint8_t boot;     /* BOOT was pressed this tick */
    uint8_t motion;
    uint8_t up;       /* a hand is over the sonar right now (menu sense) */
} input_t;

void game_go(game_t *g, screen_t scr);
void game_go_list(game_t *g, screen_t scr, int n_items);   /* cursor under the hand */
void game_play(game_t *g, sfx_t sfx);
void game_end_run(game_t *g);
int game_idle_check(game_t *g, const input_t *in);         /* 1 if the demo started */
/* Moves the cursor with the hand; returns the item picked by dwell or swipe, or -1. */
int game_menu_update(game_t *g, const input_t *in, int n_items);

void game_menu_tick(game_t *g, const input_t *in);
void game_scores_tick(game_t *g, const input_t *in);
void game_settings_tick(game_t *g, const input_t *in);
void game_calibrate_tick(game_t *g, const input_t *in);

#endif /* GAME_INTERNAL_H */
