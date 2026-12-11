/* test_fairness.c - the proof behind "every death is the player's fault":
 * a pretend hand with real sensor lag and jitter, and no shield, flies
 * 2,000 m on each of 200 seeds without crashing. */
#include "test_util.h"
#include "autopilot.h"

#define SEEDS   200
#define METRES  2000

/* Closest the drone came to anything solid this tick, px. */
static int margin(const run_t *r)
{
    int y = FX_TO_PX(r->y), best = 999;
    int32_t x = (int32_t)(r->scroll / FX_ONE) + DRONE_X;
    for (int32_t c = x / COL_W; c <= (x + DRONE_W - 1) / COL_W; c++) {
        const column_t *k = cave_col(&r->cave, c);
        if (y - k->ceil < best) best = y - k->ceil;
        if (k->floor - (y + DRONE_H) < best) best = k->floor - (y + DRONE_H);
        for (int i = 0; i < CAVE_OBS; i++) {
            const obstacle_t *o = &r->cave.obs[i];
            if (!o->alive || o->col != c)
                continue;
            int top, bot;
            cave_ob_span(o, r->tick, &top, &bot);
            int d = bot <= y ? y - bot : top - (y + DRONE_H);
            if (d < best) best = d;
        }
    }
    return best;
}

static void test_autopilot_mapping(void)
{
    calib_t c = { 50, 350 };
    CHECK_INT(autopilot_mm_for_y(FX(PLAY_TOP), c), 350);
    CHECK_INT(autopilot_mm_for_y(FX(PLAY_TOP + PLAY_H - DRONE_H), c), 50);
}

static void test_reading_cadence(void)
{
    autopilot_t a;
    run_t r;
    sense_t s;
    autopilot_init(&a, 1);
    run_init(&r, 1);
    int fresh = 0;
    for (int i = 0; i < 100; i++) {
        autopilot_sense(&a, &r, (calib_t){ 50, 350 }, &s);
        fresh += s.fresh;
        CHECK(!s.motion && !s.boot && s.light == 3000);
    }
    CHECK_INT(fresh, 50);
}

static void test_two_thousand_metres_on_every_seed(void)
{
    calib_t cal = { 50, 350 };
    int crashed = 0, worst = 999, worst_seed = 0;
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        autopilot_t a;
        hand_t h;
        run_t r;
        sense_t s;
        autopilot_init(&a, seed * 7919u);
        hand_init(&h);
        run_init(&r, seed);
        while (!r.crashed && run_metres(&r) < METRES) {
            autopilot_sense(&a, &r, cal, &s);
            hand_update(&h, &s);
            run_step(&r, hand_target_y(&h, cal), 0);
            int m = margin(&r);
            if (!r.crashed && m < worst) {
                worst = m;
                worst_seed = (int)seed;
            }
        }
        if (r.crashed) {
            crashed++;
            printf("  seed %u crashed at %d m\n", (unsigned)seed, run_metres(&r));
        }
    }
    printf("  fairness: %d/%d seeds reached %d m, closest approach %d px (seed %d)\n",
           SEEDS - crashed, SEEDS, METRES, worst, worst_seed);
    CHECK_INT(crashed, 0);
}

int main(void)
{
    test_autopilot_mapping();
    test_reading_cadence();
    test_two_thousand_metres_on_every_seed();
    return TEST_REPORT("test_fairness");
}
