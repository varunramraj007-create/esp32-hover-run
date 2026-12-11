/* test_cave.c - the generator always leaves a fair, safe path. */
#include "test_util.h"
#include "cave.h"

#define SEEDS 300
#define COLS  2500

static int ob_clear_of_path(const cave_t *c, const obstacle_t *o)
{
    const column_t *k = cave_col(c, o->col);
    if (!k)
        return 1;                       /* already recycled */
    for (uint32_t t = 0; t < 120; t++) {
        int top, bot;
        cave_ob_span(o, t, &top, &bot);
        if (bot > k->path - PASS_HALF && top < k->path + PASS_HALF)
            return 0;
        if (top < k->ceil - 1 || bot > k->floor + 1)
            return 0;                   /* sits inside the open cave */
    }
    return 1;
}

static void test_fair_everywhere(void)
{
    int gap_ok = 1, step_ok = 1, pass_ok = 1, ob_ok = 1, early_ok = 1, inside_ok = 1;
    int obstacles = 0, bubbles = 0, batteries = 0;
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        cave_t c;
        cave_init(&c, seed);
        int prev = -1;
        for (int32_t col = 0; col < COLS; col++) {
            cave_fill(&c, col);
            const column_t *k = cave_col(&c, col);
            gap_ok &= k->floor - k->ceil >= GAP_MIN;
            pass_ok &= k->ceil < k->path - PASS_HALF && k->floor > k->path + PASS_HALF;
            inside_ok &= k->ceil >= PLAY_TOP && k->floor <= PLAY_TOP + PLAY_H;
            if (prev >= 0) {
                int d = k->path - prev;
                step_ok &= d <= PATH_STEP_MAX && d >= -PATH_STEP_MAX;
            }
            prev = k->path;
            for (int i = 0; i < CAVE_OBS; i++) {
                const obstacle_t *o = &c.obs[i];
                if (!o->alive || o->col != col)
                    continue;
                obstacles++;
                bubbles += o->kind == OB_BUBBLE;
                ob_ok &= ob_clear_of_path(&c, o);
                early_ok &= cave_zone(o->col) >= 1;
                early_ok &= o->kind != OB_BUBBLE || cave_zone(o->col) == 2;
            }
            for (int i = 0; i < CAVE_BATS; i++)
                if (c.bats[i].col == col && !c.bats[i].taken) {
                    int d = c.bats[i].y - k->path;
                    batteries++;
                    pass_ok &= d >= -10 && d <= 10;
                }
        }
    }
    CHECK(gap_ok);
    CHECK(step_ok);
    CHECK(pass_ok);
    CHECK(inside_ok);
    CHECK(ob_ok);
    CHECK(early_ok);
    CHECK(obstacles > SEEDS * 100);     /* the mine and lava zones are not empty */
    CHECK(bubbles > SEEDS * 20);
    CHECK(batteries > SEEDS * 50);
}

static void test_zones_and_ramp(void)
{
    CHECK_INT(cave_zone(0), 0);
    CHECK_INT(cave_zone(ZONE_CRYSTAL_M * PX_PER_M / COL_W - 1), 0);
    CHECK_INT(cave_zone(ZONE_CRYSTAL_M * PX_PER_M / COL_W), 1);
    CHECK_INT(cave_zone(ZONE_LAVA_M * PX_PER_M / COL_W), 2);
    CHECK_INT(cave_metres(600), 300);
    CHECK_INT(cave_gap_at(0), GAP_START);
    CHECK_INT(cave_gap_at(RAMP_M * PX_PER_M / COL_W), GAP_MIN);
    CHECK_INT(cave_gap_at(100000), GAP_MIN);
}

static void test_repeatable_and_ring(void)
{
    cave_t a, b;
    cave_init(&a, 42);
    cave_init(&b, 42);
    int same = 1;
    for (int32_t col = 0; col < 10000; col++) {
        cave_fill(&a, col);
        cave_fill(&b, col);
        const column_t *x = cave_col(&a, col), *y = cave_col(&b, col);
        same &= x->ceil == y->ceil && x->floor == y->floor && x->path == y->path;
    }
    CHECK(same);
    CHECK(cave_col(&a, 9999) != NULL);
    CHECK(cave_col(&a, 9999 - CAVE_COLS + 1) != NULL);
    CHECK(cave_col(&a, 9999 - CAVE_COLS) == NULL);
    CHECK(cave_col(&a, 10000) == NULL);
    cave_fill(&a, 10000);
    CHECK(cave_col(&a, 10000) != NULL);
}

static void test_bubble_moves(void)
{
    obstacle_t o = { 0, 50, 60, OB_BUBBLE, 1, 0 };
    CHECK_INT(cave_bubble_y(&o, 0), 50);
    CHECK_INT(cave_bubble_y(&o, 60), 60);
    CHECK_INT(cave_bubble_y(&o, 120), 50);
    int top, bot;
    cave_ob_span(&o, 30, &top, &bot);
    CHECK_INT(top, 55);
    CHECK_INT(bot, 55 + OB_SIZE);
}

int main(void)
{
    test_zones_and_ramp();
    test_bubble_moves();
    test_repeatable_and_ring();
    test_fair_everywhere();
    return TEST_REPORT("test_cave");
}
