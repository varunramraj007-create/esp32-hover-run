/* test_run.c - steering, speed, collisions, shield and score. */
#include "test_util.h"
#include "run.h"

static fx_t path_target(const run_t *r)
{
    const column_t *k = cave_col(&r->cave, run_drone_col(r));
    return FX(k->path - DRONE_H / 2);
}

static void test_steering(void)
{
    run_t r;
    run_init(&r, 1);
    fx_t start = r.y, target = FX(PLAY_TOP + 80);
    int max_step = 0;
    for (int i = 0; i < 60; i++) {
        fx_t before = r.y;
        run_step(&r, r.y < target ? target : target, 0);
        fx_t d = r.y - before;
        if (d < 0) d = -d;
        if (d > max_step) max_step = (int)d;
    }
    CHECK(start != target);
    CHECK(max_step <= DRONE_VMAX);
    CHECK(max_step == DRONE_VMAX);          /* a big move uses the full speed */
    CHECK(r.y >= target - FX_ONE && r.y <= target + FX_ONE);
}

static void test_speed_ramp(void)
{
    run_t r;
    run_init(&r, 1);
    CHECK_INT(run_speed(&r), SPEED_START);
    r.scroll = FX(RAMP_M / 2 * PX_PER_M);
    CHECK_INT(run_speed(&r), (SPEED_START + SPEED_MAX) / 2);
    r.scroll = FX(RAMP_M * PX_PER_M);
    CHECK_INT(run_speed(&r), SPEED_MAX);
    r.scroll = FX(3 * RAMP_M * PX_PER_M);
    CHECK_INT(run_speed(&r), SPEED_MAX);
}

static void test_flying_the_path_is_safe_and_scores(void)
{
    run_t r;
    run_init(&r, 5);
    int picked = 0;
    while (run_drone_col(&r) < 3000 && !r.crashed) {
        uint16_t ev = run_step(&r, path_target(&r), 0);
        picked += (ev & EV_BATTERY) != 0;
    }
    CHECK(!r.crashed);
    CHECK(picked > 20);
    CHECK_INT(r.batteries, picked);
    CHECK_INT(run_metres(&r), (int)(r.scroll / FX_ONE / PX_PER_M));
    CHECK_INT(run_score(&r), (uint32_t)run_metres(&r) + BATTERY_POINTS * picked);
}

static void test_ceiling_crash_and_shield(void)
{
    run_t r;
    run_init(&r, 2);
    int t = 0;
    while (!r.crashed && t < 200) {
        run_step(&r, FX(PLAY_TOP), 0);
        t++;
    }
    CHECK(r.crashed);
    CHECK_INT(run_step(&r, FX(PLAY_TOP), 0), 0);   /* nothing after a crash */

    run_init(&r, 2);
    CHECK(run_step(&r, FX(PLAY_TOP), 1) & EV_SHIELD);
    for (int i = 0; i < SHIELD_TICKS - 5; i++)
        run_step(&r, FX(PLAY_TOP), 0);
    CHECK(!r.crashed);                              /* scraped the roof, survived */
}

static void test_shield_timing_and_no_queue(void)
{
    run_t r;
    run_init(&r, 3);
    CHECK(run_step(&r, path_target(&r), 1) & EV_SHIELD);
    int on = 1, ready = 0, shields = 0, ticks = 1;
    while (ticks < 1 + SHIELD_TICKS + SHIELD_RECHARGE + 100) {
        int press = ticks == 200;                   /* during recharge: ignored */
        uint16_t ev = run_step(&r, path_target(&r), press);
        on += r.shield > 0;
        ready += (ev & EV_READY) != 0;
        shields += (ev & EV_SHIELD) != 0;
        if (ev & EV_READY)
            CHECK_INT(ticks, SHIELD_TICKS + SHIELD_RECHARGE);
        ticks++;
    }
    CHECK_INT(on, SHIELD_TICKS);
    CHECK_INT(ready, 1);
    CHECK_INT(shields, 0);
    CHECK_INT(r.recharge, 0);
    CHECK(!r.crashed);
}

int main(void)
{
    test_steering();
    test_speed_ramp();
    test_flying_the_path_is_safe_and_scores();
    test_ceiling_crash_and_shield();
    test_shield_timing_and_no_queue();
    return TEST_REPORT("test_run");
}
