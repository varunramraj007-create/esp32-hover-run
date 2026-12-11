/* test_rng.c - the PRNG is repeatable and stays in range. */
#include "test_util.h"
#include "rng.h"

static void test_repeatable(void)
{
    rng_t a, b;
    rng_seed(&a, 1234);
    rng_seed(&b, 1234);
    int same = 1;
    for (int i = 0; i < 100; i++)
        same &= rng_next(&a) == rng_next(&b);
    CHECK(same);
}

static void test_zero_seed(void)
{
    rng_t r;
    rng_seed(&r, 0);
    CHECK(rng_next(&r) != 0);
    CHECK(rng_next(&r) != 0);
}

static void test_range(void)
{
    rng_t r;
    rng_seed(&r, 99);
    int lo_hit = 0, hi_hit = 0, inside = 1;
    for (int i = 0; i < 10000; i++) {
        int v = rng_range(&r, -3, 3);
        inside &= v >= -3 && v <= 3;
        lo_hit |= v == -3;
        hi_hit |= v == 3;
    }
    CHECK(inside);
    CHECK(lo_hit && hi_hit);
    CHECK_INT(rng_range(&r, 5, 5), 5);
}

int main(void)
{
    test_repeatable();
    test_zero_seed();
    test_range();
    return TEST_REPORT("test_rng");
}
