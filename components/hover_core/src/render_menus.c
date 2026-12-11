/* render_menus.c - boot, title, lists (menu, scores, settings, pause),
 * calibration, and the prompts drawn over a run. */
#include <string.h>
#include "render_internal.h"
#include "sprites.h"
#include "tuning.h"

#define ROW_H     26
#define BLINK(t)  (((t) / 20) & 1)

char *render_utoa(uint32_t v, char *buf)
{
    char tmp[11];
    int n = 0;
    do {
        tmp[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    for (int i = 0; i < n; i++)
        buf[i] = tmp[n - 1 - i];
    buf[n] = '\0';
    return buf;
}

void render_text_shadow(strip_t *s, int x, int y, const char *t, uint16_t c, int scale)
{
    draw_text(s, x + 1, y + 1, t, C_BLACK, scale);
    draw_text(s, x, y, t, c, scale);
}

void render_text_centre(strip_t *s, int y, const char *t, uint16_t c, int scale)
{
    render_text_shadow(s, (SCREEN_W - draw_text_width(t, scale)) / 2, y, t, c, scale);
}

void render_panel(strip_t *s, int x, int y, int w, int h)
{
    draw_fill(s, x, y, w, h, C_EDGE);
    draw_fill(s, x + 1, y + 1, w - 2, h - 2, C_PANEL);
}

void render_bar(strip_t *s, int x, int y, int w, int h, int part, int whole, uint16_t c)
{
    if (part > whole)
        part = whole;
    draw_fill(s, x, y, w, h, C_DIM);
    draw_fill(s, x + 1, y + 1, (w - 2) * part / whole, h - 2, c);
}

/* A list of items: the cursor row is highlighted, with the dwell bar under it. */
static void draw_list(strip_t *s, const game_t *g, const char *const *items, int n,
                      int px, int pw, int y)
{
    for (int i = 0; i < n; i++, y += ROW_H) {
        int sel = i == g->cursor;
        if (sel) {
            draw_fill(s, px + 12, y - 4, pw - 24, 22, C_CYAN);
            if (g->armed && g->dwell)
                draw_fill(s, px + 12, y + 16, (pw - 24) * g->dwell / DWELL_TICKS, 2, C_YELLOW);
        }
        draw_text(s, (SCREEN_W - draw_text_width(items[i], 2)) / 2, y, items[i],
                  sel ? C_PANEL : C_WHITE, 2);
    }
}

static void boot(strip_t *s, const game_t *g)
{
    draw_fill(s, 0, 0, SCREEN_W, SCREEN_H, C_BLACK);
    draw_sprite(s, &SPR_DRONE0, (SCREEN_W - SPR_DRONE0.w) / 2, 88 + (int)((g->scr_ticks / 8) & 1), 0, 0);
    render_text_centre(s, 116, "HOVER RUN", C_YELLOW, 3);
    render_bar(s, 60, 160, 120, 4, (int)g->scr_ticks, BOOT_TICKS, C_CYAN);
}

static void title(strip_t *s, const game_t *g)
{
    char buf[24] = "BEST ";
    render_text_centre(s, 36, "HOVER RUN", C_YELLOW, 3);
    render_text_centre(s, 64, "a hand-wave cave flight", C_GREY, 1);
    draw_sprite(s, &SPR_HAND, (SCREEN_W - SPR_HAND.w) / 2, 158, 0, 0);
    render_text_centre(s, 176, "RAISE HAND TO PLAY", C_WHITE, 2);
    if (g->armed && g->up_ticks)
        render_bar(s, 60, 194, 120, 6, (int)g->up_ticks, TITLE_HOLD, C_YELLOW);
    render_text_centre(s, 208, "swipe for menu", C_GREY, 1);
    if (g->save.best) {
        render_utoa(g->save.best, buf + 5);
        render_text_centre(s, 222, buf, C_YELLOW, 1);
    }
}

static void list_screen(strip_t *s, const game_t *g, const char *head,
                        const char *const *items, int n, int y)
{
    render_panel(s, 20, 24, 200, 200);
    render_text_centre(s, 34, head, C_YELLOW, 2);
    draw_list(s, g, items, n, 20, 200, y);
    render_text_centre(s, 210, "rest hand to pick, swipe = OK", C_GREY, 1);
}

static void menu(strip_t *s, const game_t *g)
{
    static const char *const ITEMS[MENU_COUNT] = { "PLAY", "CALIBRATE", "SCORES", "SETTINGS", "BACK" };
    list_screen(s, g, "MENU", ITEMS, MENU_COUNT, 66);
}

static void scores(strip_t *s, const game_t *g)
{
    static const char *const BACK[1] = { "BACK" };
    list_screen(s, g, "TOP 5", BACK, 1, 182);
    for (int i = 0; i < SAVE_TOP; i++) {
        char line[16] = "1  ";
        line[0] = (char)('1' + i);
        if (g->save.top[i])
            render_utoa(g->save.top[i], line + 3);
        else
            strcpy(line + 3, "-");
        draw_text(s, 64, 62 + i * 22, line, i == g->last_rank ? C_LIME : C_WHITE, 2);
    }
}

static void settings(strip_t *s, const game_t *g)
{
    char bright[12] = "BRIGHT 0/5";
    bright[7] = (char)('1' + g->save.brightness);
    const char *items[SET_COUNT] = {
        g->save.sound_on ? "SOUND ON" : "SOUND OFF",
        g->save.hum_on ? "HUM ON" : "HUM OFF",
        bright, "BACK",
    };
    list_screen(s, g, "SETTINGS", items, SET_COUNT, 70);
}

static void calibrate(strip_t *s, const game_t *g)
{
    static const char *const LINE1[] = { "Hold hand LOW", "Now hold HIGH", "Saved!", "Too close" };
    static const char *const LINE2[] = { "about 5 cm above the sensor", "about 35 cm above it",
                                         "", "move further apart - again" };
    static const uint16_t COLOUR[] = { C_WHITE, C_WHITE, C_LIME, C_RED };
    render_panel(s, 20, 24, 200, 200);
    render_text_centre(s, 34, "CALIBRATE", C_YELLOW, 2);
    render_text_centre(s, 70, LINE1[g->cal_step], COLOUR[g->cal_step], 2);
    render_text_centre(s, 92, LINE2[g->cal_step], C_GREY, 1);
    int mm = hand_mm(&g->hand);
    char buf[16] = "no hand";
    if (mm >= 0)
        strcat(render_utoa((uint32_t)mm, buf), " mm");
    render_text_centre(s, 122, buf, C_WHITE, 2);
    render_bar(s, 40, 146, 160, 8, mm < 0 ? 0 : mm, HAND_MAX_MM, C_CYAN);
    if (g->cal_step <= CAL_HIGH)
        render_bar(s, 40, 166, 160, 6, g->cal_hold, CAL_HOLD_TICKS, C_YELLOW);
    render_text_centre(s, 210, "BOOT = back", C_GREY, 1);
}

static void pause(strip_t *s, const game_t *g)
{
    static const char *const ITEMS[PAUSE_COUNT] = { "RESUME", "QUIT" };
    render_panel(s, 40, 64, 160, 112);
    render_text_centre(s, 74, "PAUSED", C_YELLOW, 2);
    draw_list(s, g, ITEMS, PAUSE_COUNT, 40, 160, 106);
    render_text_centre(s, 160, "BOOT = resume", C_GREY, 1);
}

static void hand_lost(strip_t *s)
{
    render_panel(s, 24, 80, 192, 84);
    draw_sprite(s, &SPR_HAND, (SCREEN_W - SPR_HAND.w) / 2, 88, 0, 0);
    render_text_centre(s, 108, "Show your hand", C_WHITE, 2);
    render_text_centre(s, 136, "the run waits for you", C_GREY, 1);
    render_text_centre(s, 148, "BOOT = pause", C_GREY, 1);
}

static void countdown(strip_t *s, const game_t *g)
{
    char n[2] = { (char)('3' - g->scr_ticks * 3 / COUNTDOWN_TICKS), '\0' };
    render_text_centre(s, 80, n, C_YELLOW, 6);
    render_text_centre(s, 132, "steer into the gap", C_WHITE, 1);
}

static void results(strip_t *s, const game_t *g)
{
    if (g->scr_ticks < CRASH_SHOW_TICKS)
        return;
    char buf[40];
    render_panel(s, 24, 36, 192, 168);
    render_text_centre(s, 46, "CRASHED", C_RED, 3);
    render_text_centre(s, 78, "SCORE", C_GREY, 1);
    render_text_centre(s, 90, render_utoa(run_score(&g->run), buf), C_YELLOW, 3);
    strcat(render_utoa((uint32_t)run_metres(&g->run), buf), " m  +  ");
    strcat(render_utoa(g->run.batteries, buf + strlen(buf)), " batteries");
    render_text_centre(s, 120, buf, C_WHITE, 1);
    if (g->new_best) {
        if (BLINK(g->scr_ticks))
            render_text_centre(s, 140, "NEW BEST!", C_LIME, 2);
    } else if (g->last_rank >= 0) {
        strcpy(buf, "#1 in top 5");
        buf[1] = (char)('1' + g->last_rank);
        render_text_centre(s, 140, buf, C_LIME, 2);
    } else {
        strcpy(buf, "BEST ");
        render_text_centre(s, 144, render_utoa(g->save.best, buf + 5) - 5, C_GREY, 1);
    }
    if (g->scr_ticks >= RESULTS_MIN) {
        render_text_centre(s, 176, "swipe, or lower your", C_GREY, 1);
        render_text_centre(s, 186, "hand and raise it again", C_GREY, 1);
    }
}

static void demo(strip_t *s, const game_t *g)
{
    if (BLINK(g->scr_ticks))
        render_text_centre(s, 24, "DEMO", C_YELLOW, 2);
    render_text_centre(s, 224, "raise your hand to play", C_WHITE, 1);
}

void render_screen(strip_t *s, const game_t *g)
{
    if (g->scr == SCR_BOOT) {
        boot(s, g);
        return;
    }
    int in_run = g->scr >= SCR_RUN;
    render_play(s, g, in_run);
    switch (g->scr) {
    case SCR_TITLE:     title(s, g); break;
    case SCR_MENU:      menu(s, g); break;
    case SCR_SCORES:    scores(s, g); break;
    case SCR_SETTINGS:  settings(s, g); break;
    case SCR_CALIBRATE: calibrate(s, g); break;
    case SCR_PAUSE:     pause(s, g); break;
    case SCR_HAND_LOST: hand_lost(s); break;
    case SCR_COUNTDOWN: countdown(s, g); break;
    case SCR_RESULTS:   results(s, g); break;
    case SCR_DEMO:      demo(s, g); break;
    default:            break;
    }
}
