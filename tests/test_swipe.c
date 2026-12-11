/* test_swipe.c - LDR swipe detection. */
#include "test_util.h"
#include "swipe.h"
#include "rng.h"

static int run_level(swipe_t *s, int level, int ticks)
{
    int fired = 0;
    for (int i = 0; i < ticks; i++)
        fired += swipe_update(s, (uint16_t)level);
    return fired;
}

static void test_one_swipe_fires_on_recovery(void)
{
    swipe_t s;
    swipe_init(&s);
    CHECK_INT(run_level(&s, 3000, 200), 0);
    CHECK_INT(run_level(&s, 1200, 8), 0);
    CHECK_INT(swipe_update(&s, 3000), 1);
    CHECK_INT(run_level(&s, 3000, 100), 0);
}

static void test_slow_ramp_never_fires(void)
{
    swipe_t s;
    swipe_init(&s);
    run_level(&s, 3000, 200);
    int fired = 0;
    for (int i = 0; i <= 300; i++)
        fired += swipe_update(&s, (uint16_t)(3000 - i * 2000 / 300));
    fired += run_level(&s, 1000, 200);
    CHECK_INT(fired, 0);
}

static void test_lamp_off_then_swipe(void)
{
    swipe_t s;
    swipe_init(&s);
    run_level(&s, 3000, 200);
    CHECK_INT(run_level(&s, 800, 200), 0);     /* lamp off: stays dark */
    CHECK_INT(run_level(&s, 300, 8), 0);       /* swipe in the darker room */
    CHECK_INT(swipe_update(&s, 800), 1);
}

static void test_cooldown(void)
{
    swipe_t s;
    swipe_init(&s);
    run_level(&s, 3000, 200);
    int fired = run_level(&s, 1200, 8);
    fired += run_level(&s, 3000, 10);
    fired += run_level(&s, 1200, 8);
    fired += run_level(&s, 3000, 10);
    CHECK_INT(fired, 1);
}

static void test_noisy_extremes_never_fire(void)
{
    static const int levels[] = { 0, 4095 };
    for (int k = 0; k < 2; k++) {
        swipe_t s;
        rng_t r;
        swipe_init(&s);
        rng_seed(&r, 7);
        int fired = 0;
        for (int i = 0; i < 5000; i++) {
            int v = levels[k] + rng_range(&r, -30, 30);
            if (v < 0) v = 0;
            if (v > 4095) v = 4095;
            fired += swipe_update(&s, (uint16_t)v);
        }
        CHECK_INT(fired, 0);
    }
}

static void test_long_dip_is_not_a_swipe(void)
{
    swipe_t s;
    swipe_init(&s);
    run_level(&s, 3000, 200);
    int fired = run_level(&s, 1200, 60);
    fired += run_level(&s, 3000, 100);
    CHECK_INT(fired, 0);
}

int main(void)
{
    test_one_swipe_fires_on_recovery();
    test_slow_ramp_never_fires();
    test_lamp_off_then_swipe();
    test_cooldown();
    test_noisy_extremes_never_fire();
    test_long_dip_is_not_a_swipe();
    return TEST_REPORT("test_swipe");
}
