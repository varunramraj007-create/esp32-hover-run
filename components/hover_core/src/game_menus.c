/* game_menus.c - hand-driven lists (menu, scores, settings) and calibration.
 *
 * The hand's height picks the highlighted item (top item = hand high).
 * Resting on an item for DWELL_TICKS picks it, but only when "armed": a
 * hand that was already up when the list appeared, or that just picked
 * something, must first move to another item or leave and come back.
 * A swipe picks the highlighted item at any time. */
#include <stdlib.h>
#include "game_internal.h"
#include "tuning.h"

#define BAND        16      /* sub-steps per item */
#define EDGE        3       /* stay this deep inside an item before switching */
#define CAL_MOVE_MM 20      /* HIGH must start this far from LOW */

static int hand_pos16(const game_t *g, int n)
{
    calib_t c = calib_or_default(g->save.calib);
    int mm = hand_mm(&g->hand);
    if (mm < 0)
        return -1;
    int pos = (mm - c.near_mm) * n * BAND / (c.far_mm - c.near_mm);
    if (pos < 0)
        pos = BAND / 2;
    if (pos >= n * BAND)
        pos = (n - 1) * BAND + BAND / 2;
    return pos;
}

int game_menu_item_at(const game_t *g, int n_items)
{
    int pos = hand_pos16(g, n_items);
    return pos < 0 ? -1 : n_items - 1 - pos / BAND;
}

void game_go_list(game_t *g, screen_t scr, int n_items)
{
    game_go(g, scr);
    int item = game_menu_item_at(g, n_items);
    g->cursor = (int8_t)(item >= 0 ? item : 0);
}

int game_menu_update(game_t *g, const input_t *in, int n)
{
    int pos = in->up ? hand_pos16(g, n) : -1;
    if (pos < 0) {
        g->armed = 1;
        g->dwell = 0;
    } else {
        int item = n - 1 - pos / BAND, inner = pos % BAND;
        int clear = inner >= EDGE && inner < BAND - EDGE;
        if (item != g->cursor && (clear || g->cursor >= n)) {
            g->cursor = (int8_t)item;
            g->armed = 1;
            g->dwell = 0;
            game_play(g, SFX_MOVE);
        } else if (g->armed && ++g->dwell >= DWELL_TICKS) {
            pos = -2;                              /* picked by dwell */
        }
    }
    if (!in->swiped && pos != -2)
        return -1;
    g->armed = 0;
    g->dwell = 0;
    game_play(g, SFX_SELECT);
    return g->cursor;
}

void game_menu_tick(game_t *g, const input_t *in)
{
    if (game_idle_check(g, in))
        return;
    if (in->boot) {
        game_go(g, SCR_TITLE);
        return;
    }
    switch (game_menu_update(g, in, MENU_COUNT)) {
    case MENU_PLAY:      game_start_run(g); break;
    case MENU_CALIBRATE: game_go(g, SCR_CALIBRATE); break;
    case MENU_SCORES:    game_go_list(g, SCR_SCORES, 1); break;
    case MENU_SETTINGS:  game_go_list(g, SCR_SETTINGS, SET_COUNT); break;
    case MENU_BACK:      game_go(g, SCR_TITLE); break;
    default: break;
    }
}

void game_scores_tick(game_t *g, const input_t *in)
{
    if (game_idle_check(g, in))
        return;
    if (in->boot || game_menu_update(g, in, 1) >= 0)
        game_go_list(g, SCR_MENU, MENU_COUNT);
}

void game_settings_tick(game_t *g, const input_t *in)
{
    if (game_idle_check(g, in))
        return;
    if (in->boot) {
        game_go_list(g, SCR_MENU, MENU_COUNT);
        return;
    }
    save_t *s = &g->save;
    switch (game_menu_update(g, in, SET_COUNT)) {
    case SET_SOUND:
        s->sound_on = !s->sound_on;
        sound_set_muted(&g->sound, !s->sound_on);
        break;
    case SET_HUM:    s->hum_on = !s->hum_on; break;
    case SET_BRIGHT: s->brightness = (uint8_t)((s->brightness + 1) % (SAVE_BRIGHT_MAX + 1)); break;
    case SET_BACK:   game_go_list(g, SCR_MENU, MENU_COUNT); return;
    default:         return;
    }
    g->save_dirty = 1;
}

static void cal_record(game_t *g, int mm)
{
    g->cal_hold = 0;
    if (g->cal_step == CAL_LOW) {
        g->cal_near = (int16_t)mm;
        g->cal_step = CAL_HIGH;
        game_play(g, SFX_SELECT);
        return;
    }
    calib_t c = { g->cal_near, (int16_t)mm };
    if (calib_valid(c)) {
        g->save.calib = c;
        g->save_dirty = 1;
        g->cal_step = CAL_SAVED;
        game_play(g, SFX_BEST);
    } else {
        g->cal_step = CAL_RETRY;
        game_play(g, SFX_SMASH);
    }
}

static void cal_measure(game_t *g, const input_t *in)
{
    int mm = hand_mm(&g->hand);
    if (!in->up || abs(mm - g->cal_start) > CAL_MOVE_MM)
        g->cal_start = -1;                 /* the hand left or moved: LOW may start */
    int waiting_low = g->cal_step == CAL_LOW && g->cal_start >= 0;
    int too_close = g->cal_step == CAL_HIGH && abs(mm - g->cal_near) <= CAL_MOVE_MM;
    if (!in->up || waiting_low || too_close) {
        g->cal_hold = 0;
        return;
    }
    if (g->cal_hold == 0 || abs(mm - g->cal_ref) > CAL_STEADY_MM) {
        g->cal_ref = (int16_t)mm;
        g->cal_hold = 1;
        return;
    }
    if (++g->cal_hold >= CAL_HOLD_TICKS)
        cal_record(g, g->cal_ref);
}

void game_calibrate_tick(game_t *g, const input_t *in)
{
    if (in->boot) {
        game_go_list(g, SCR_MENU, MENU_COUNT);
        return;
    }
    if (g->cal_step == CAL_LOW || g->cal_step == CAL_HIGH) {
        cal_measure(g, in);
        return;
    }
    if (++g->cal_hold < CAL_HOLD_TICKS)
        return;
    if (g->cal_step == CAL_SAVED) {
        game_go_list(g, SCR_MENU, MENU_COUNT);
    } else {
        g->cal_step = CAL_LOW;
        g->cal_hold = 0;
        g->cal_start = (int16_t)(in->up ? hand_mm(&g->hand) : -1);
    }
}
