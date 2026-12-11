/* test_game.c - screens and hand-driven menus, driven by sensor values. */
#include <stdlib.h>
#include "test_util.h"
#include "game.h"

#define NO_HAND -1
#define ROOM    3000

static game_t g;

static void tick(int mm, uint16_t light, int motion, int boot)
{
    sense_t s = { (int16_t)mm, (uint8_t)(mm >= 0), light, (uint8_t)motion, (uint8_t)boot };
    game_tick(&g, &s, 0, 0);
}

static void hold(int mm, int n)
{
    for (int i = 0; i < n; i++)
        tick(mm, ROOM, 0, 0);
}

static void swipe(int mm)
{
    for (int i = 0; i < 8; i++)
        tick(mm, 1200, 0, 0);
    tick(mm, ROOM, 0, 0);
}

static void press_boot(int mm)
{
    tick(mm, ROOM, 0, 1);
    tick(mm, ROOM, 0, 0);
}

static void fresh_title(void)
{
    save_t s;
    save_defaults(&s);
    game_init(&g, &s, 1);
    hold(NO_HAND, BOOT_TICKS + 1);
}

static void test_boot_then_title(void)
{
    save_t s;
    save_defaults(&s);
    game_init(&g, &s, 1);
    CHECK_INT(g.scr, SCR_BOOT);
    hold(NO_HAND, BOOT_TICKS - 1);
    CHECK_INT(g.scr, SCR_BOOT);
    hold(NO_HAND, 2);
    CHECK_INT(g.scr, SCR_TITLE);
}

static void test_hold_to_play(void)
{
    fresh_title();
    hold(200, TITLE_HOLD - 1);
    CHECK_INT(g.scr, SCR_TITLE);
    hold(200, 1);
    CHECK_INT(g.scr, SCR_COUNTDOWN);    /* every run starts with 3-2-1 */
    hold(200, COUNTDOWN_TICKS);
    CHECK_INT(g.scr, SCR_RUN);
}

static void test_menu_needs_a_fresh_move(void)
{
    fresh_title();
    hold(200, 20);
    swipe(200);                         /* menu opens with the hand already up */
    CHECK_INT(g.scr, SCR_MENU);
    CHECK_INT(g.cursor, MENU_SCORES);
    hold(200, 300);
    CHECK_INT(g.scr, SCR_MENU);         /* resting hand never selects */
    hold(140, DWELL_TICKS + 5);         /* moved to Settings and rested */
    CHECK_INT(g.scr, SCR_SETTINGS);
}

static void test_swipe_selects_and_boot_backs_out(void)
{
    fresh_title();
    swipe(NO_HAND);
    CHECK_INT(g.scr, SCR_MENU);
    press_boot(NO_HAND);
    CHECK_INT(g.scr, SCR_TITLE);
    hold(NO_HAND, SWIPE_COOLDOWN + 5);  /* swipes have a cooldown */
    swipe(NO_HAND);
    CHECK_INT(g.scr, SCR_MENU);
    hold(320, 5);
    CHECK_INT(g.cursor, MENU_PLAY);
    hold(320, 25);
    swipe(320);
    CHECK_INT(g.scr, SCR_COUNTDOWN);
}

static void start_run(void)
{
    fresh_title();
    hold(200, TITLE_HOLD + COUNTDOWN_TICKS);
}

static void test_hand_lost_and_countdown(void)
{
    start_run();
    CHECK_INT(g.scr, SCR_RUN);
    hold(200, 60);
    hold(NO_HAND, HAND_LOST_TICKS - 1);
    CHECK_INT(g.scr, SCR_RUN);
    hold(NO_HAND, 2);
    CHECK_INT(g.scr, SCR_HAND_LOST);
    fx_t frozen = g.run.scroll;
    hold(NO_HAND, 200);
    CHECK_INT(g.run.scroll, frozen);
    hold(200, HAND_BACK_TICKS + 1);
    CHECK_INT(g.scr, SCR_COUNTDOWN);
    swipe(200);                         /* not a shield, not queued */
    hold(200, COUNTDOWN_TICKS - 20);
    CHECK_INT(g.scr, SCR_COUNTDOWN);
    hold(200, 20);
    CHECK_INT(g.scr, SCR_RUN);
    hold(200, 5);
    CHECK_INT(g.run.shield, 0);
    CHECK_INT(g.run.recharge, 0);
    CHECK(g.run.scroll > frozen);
}

static void test_boot_pauses_and_resumes(void)
{
    start_run();
    hold(200, 30);
    press_boot(200);
    CHECK_INT(g.scr, SCR_PAUSE);
    fx_t frozen = g.run.scroll;
    hold(200, 300);                     /* resting hand doesn't pick Resume/Quit */
    CHECK_INT(g.scr, SCR_PAUSE);
    CHECK_INT(g.run.scroll, frozen);
    press_boot(200);
    CHECK_INT(g.scr, SCR_COUNTDOWN);
}

static void crash_now(void)
{
    start_run();
    hold(200, 120);                     /* bank a few metres first */
    int t = 0;
    while (g.scr == SCR_RUN && t++ < 400)
        tick(600, ROOM, 0, 0);          /* hand high: fly into the roof */
}

static void test_crash_results_and_best(void)
{
    crash_now();
    CHECK_INT(g.scr, SCR_RESULTS);
    CHECK(g.save.best > 0);
    CHECK_INT(g.save.best, run_score(&g.run));
    CHECK_INT(g.save_dirty, 1);
    CHECK_INT(g.last_rank, 0);
    CHECK_INT(g.new_best, 1);
}

static void test_results_without_a_hand_never_pauses(void)
{
    crash_now();
    int lost = 0;
    for (int i = 0; i < RESULTS_TIMEOUT - 5; i++) {
        tick(NO_HAND, ROOM, 0, 0);
        lost |= g.scr == SCR_HAND_LOST;
    }
    CHECK(!lost);
    CHECK_INT(g.scr, SCR_RESULTS);
    hold(NO_HAND, 10);
    CHECK_INT(g.scr, SCR_TITLE);
}

static void test_results_wait_for_hand_to_leave(void)
{
    crash_now();
    hold(300, 300);
    CHECK_INT(g.scr, SCR_RESULTS);
    hold(NO_HAND, AWAY_TICKS + 5);
    hold(300, 2);
    CHECK_INT(g.scr, SCR_TITLE);
    hold(300, TITLE_HOLD + 2);          /* keep holding: next run starts */
    CHECK_INT(g.scr, SCR_COUNTDOWN);
}

static void test_demo_and_wake(void)
{
    fresh_title();
    hold(NO_HAND, DEMO_IDLE - 5);
    CHECK_INT(g.scr, SCR_TITLE);
    hold(NO_HAND, 10);
    CHECK_INT(g.scr, SCR_DEMO);
    CHECK_INT(game_brightness_pct(&g), 10);
    int lost = 0;
    for (int i = 0; i < 3000; i++) {
        tick(NO_HAND, ROOM, 0, 0);
        lost |= g.scr != SCR_DEMO;
    }
    CHECK(!lost);
    CHECK(run_metres(&g.run) > 0);
    tick(NO_HAND, ROOM, 1, 0);
    CHECK_INT(g.scr, SCR_TITLE);
    CHECK_INT(game_brightness_pct(&g), 80);
}

static void open_menu_item(int mm)
{
    fresh_title();
    swipe(NO_HAND);
    hold(mm, 30);
    swipe(mm);
}

static void test_calibrate(void)
{
    open_menu_item(260);
    CHECK_INT(g.scr, SCR_CALIBRATE);
    hold(80, CAL_HOLD_TICKS + 5);
    CHECK_INT(g.cal_step, CAL_HIGH);
    hold(320, CAL_HOLD_TICKS + 5);
    CHECK_INT(g.cal_step, CAL_SAVED);
    CHECK_INT(g.save.calib.near_mm, 80);
    CHECK_INT(g.save.calib.far_mm, 320);
    CHECK_INT(g.save_dirty, 1);
    hold(NO_HAND, 100);
    CHECK_INT(g.scr, SCR_MENU);

    open_menu_item(260);
    hold(150, CAL_HOLD_TICKS + 5);
    hold(200, CAL_HOLD_TICKS + 5);
    CHECK_INT(g.cal_step, CAL_RETRY);
    CHECK_INT(g.save.calib.near_mm, CAL_NEAR_MM);
    hold(NO_HAND, 100);
    CHECK_INT(g.cal_step, CAL_LOW);
}

static void test_settings(void)
{
    open_menu_item(140);
    CHECK_INT(g.scr, SCR_SETTINGS);
    g.save_dirty = 0;
    hold(320, 30);
    swipe(320);
    CHECK_INT(g.save.sound_on, 0);
    CHECK_INT(g.save_dirty, 1);
    hold(240, 30);
    swipe(240);
    CHECK_INT(g.save.hum_on, 1);
    hold(160, 30);
    swipe(160);
    CHECK_INT(g.save.brightness, 4);
    hold(160, 30);
    swipe(160);
    CHECK_INT(g.save.brightness, 0);
    CHECK_INT(game_brightness_pct(&g), 20);
    hold(80, 30);
    swipe(80);
    CHECK_INT(g.scr, SCR_MENU);
}

static void test_run_start_countdown_steers_without_scrolling(void)
{
    fresh_title();
    hold(600, TITLE_HOLD);              /* "raise hand to play", hand high */
    CHECK_INT(g.scr, SCR_COUNTDOWN);
    fx_t y0 = g.run.y;
    hold(600, 60);
    CHECK_INT(g.run.scroll, 0);
    CHECK(g.run.y < y0);                /* the drone follows the hand up */
    CHECK_INT(g.run.crashed, 0);
    hold(200, COUNTDOWN_TICKS);         /* the player lines up with the gap */
    CHECK_INT(g.scr, SCR_RUN);
    hold(200, 120);
    CHECK_INT(g.scr, SCR_RUN);
    CHECK(g.run.scroll > 0);
}

static void test_menu_play_gets_a_countdown(void)
{
    fresh_title();
    swipe(NO_HAND);
    hold(320, DWELL_TICKS + 10);        /* rest on PLAY, the top item */
    CHECK_INT(g.scr, SCR_COUNTDOWN);
    hold(320, COUNTDOWN_TICKS / 2);
    hold(200, COUNTDOWN_TICKS / 2 + 120);
    CHECK_INT(g.scr, SCR_RUN);
}

static void test_resume_lines_up_the_drone(void)
{
    start_run();
    hold(200, 60);
    hold(NO_HAND, HAND_LOST_TICKS + 2);
    CHECK_INT(g.scr, SCR_HAND_LOST);
    hold(110, HAND_BACK_TICKS + 1);     /* back, but much lower */
    CHECK_INT(g.scr, SCR_COUNTDOWN);
    fx_t frozen = g.run.scroll;
    hold(110, COUNTDOWN_TICKS - 20);
    CHECK_INT(g.run.scroll, frozen);
    fx_t target = hand_target_y(&g.hand, g.save.calib);
    CHECK(abs(g.run.y - target) <= FX(1));
}

static void test_pause_with_a_low_hand_stays_paused(void)
{
    start_run();
    hold(120, 30);
    press_boot(120);
    CHECK_INT(g.scr, SCR_PAUSE);
    hold(120, DWELL_TICKS * 3);         /* the hand was already there: no pick */
    CHECK_INT(g.scr, SCR_PAUSE);
}

static void test_calibrate_ignores_the_hand_that_picked_it(void)
{
    fresh_title();
    swipe(NO_HAND);
    hold(260, DWELL_TICKS + 10);        /* rest on CALIBRATE */
    CHECK_INT(g.scr, SCR_CALIBRATE);
    hold(260, CAL_HOLD_TICKS * 2);
    CHECK_INT(g.cal_step, CAL_LOW);     /* still waiting for the low hand */
    hold(70, CAL_HOLD_TICKS + 5);
    CHECK_INT(g.cal_step, CAL_HIGH);
    CHECK_INT(g.cal_near, 70);
}

static void test_hum_follows_height(void)
{
    start_run();
    g.save.hum_on = 1;
    hold(150, 40);
    uint16_t low = g.sound.hum_hz;
    hold(260, 40);
    uint16_t high = g.sound.hum_hz;
    CHECK(low > 0);
    CHECK(high > low);                  /* higher drone, higher pitch */
}

int main(void)
{
    test_boot_then_title();
    test_hold_to_play();
    test_menu_needs_a_fresh_move();
    test_swipe_selects_and_boot_backs_out();
    test_hand_lost_and_countdown();
    test_boot_pauses_and_resumes();
    test_crash_results_and_best();
    test_results_without_a_hand_never_pauses();
    test_results_wait_for_hand_to_leave();
    test_demo_and_wake();
    test_calibrate();
    test_settings();
    test_run_start_countdown_steers_without_scrolling();
    test_menu_play_gets_a_countdown();
    test_resume_lines_up_the_drone();
    test_pause_with_a_low_hand_stays_paused();
    test_calibrate_ignores_the_hand_that_picked_it();
    test_hum_follows_height();
    return TEST_REPORT("test_game");
}
