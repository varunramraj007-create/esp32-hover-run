/* test_hand.c - hand filter, presence, calibration mapping. */
#include "test_util.h"
#include "hand.h"
#include "tuning.h"

#define BOTTOM_PX (PLAY_TOP + PLAY_H - DRONE_H)

static void feed(hand_t *h, int mm, int ticks)
{
    sense_t s = { (int16_t)mm, 1, 3000, 0, 0 };
    for (int i = 0; i < ticks; i++)
        hand_update(h, &s);
}

static void idle(hand_t *h, int ticks)
{
    sense_t s = { -1, 0, 3000, 0, 0 };
    for (int i = 0; i < ticks; i++)
        hand_update(h, &s);
}

static void test_steady_and_spikes(void)
{
    hand_t h;
    hand_init(&h);
    CHECK(!hand_present(&h));
    CHECK_INT(hand_mm(&h), -1);
    feed(&h, 200, 5);
    CHECK(hand_present(&h));
    CHECK_INT(hand_mm(&h), 200);
    feed(&h, 900, 1);                       /* out of range: ignored */
    CHECK_INT(hand_mm(&h), 200);
    feed(&h, 450, 1);                       /* in range, but a lone spike */
    CHECK_INT(hand_mm(&h), 200);
    feed(&h, 200, 1);
    CHECK_INT(hand_mm(&h), 200);
}

static void test_jitter(void)
{
    hand_t h;
    hand_init(&h);
    static const int j[] = { 0, 5, -5, 3, -2, 5, -4 };
    int worst = 0;
    for (int i = 0; i < 70; i++) {
        feed(&h, 200 + j[i % 7], 1);
        int d = hand_mm(&h) - 200;
        if (d < 0) d = -d;
        if (d > worst) worst = d;
    }
    CHECK(worst <= 5);
}

static void test_out_of_range_is_no_hand(void)
{
    static const int bad[] = { 0, 10, 19, 601, 2000 };
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        hand_t h;
        hand_init(&h);
        feed(&h, bad[i], HAND_LOST_TICKS + 5);
        CHECK(!hand_present(&h));
        CHECK_INT(hand_mm(&h), -1);
    }
    hand_t h;
    hand_init(&h);
    feed(&h, 200, 3);
    feed(&h, 2000, HAND_LOST_TICKS);         /* ceiling echo after the hand left */
    CHECK(!hand_present(&h));
}

static void test_presence_timing(void)
{
    hand_t h;
    hand_init(&h);
    feed(&h, 200, 10);
    CHECK_INT(hand_steady_ticks(&h), 10);
    idle(&h, 80);
    CHECK(hand_present(&h));
    CHECK_INT(hand_mm(&h), 200);             /* short dropout holds the height */
    idle(&h, 10);
    CHECK(!hand_present(&h));
    CHECK_INT(hand_steady_ticks(&h), 0);
    feed(&h, 300, 1);                        /* comes back fresh, no old median */
    CHECK_INT(hand_mm(&h), 300);
}

static void test_mapping(void)
{
    calib_t c = { 50, 350 };
    hand_t h;
    hand_init(&h);
    feed(&h, 50, 3);
    CHECK_INT(FX_TO_PX(hand_target_y(&h, c)), BOTTOM_PX);
    hand_init(&h);
    feed(&h, 350, 3);
    CHECK_INT(FX_TO_PX(hand_target_y(&h, c)), PLAY_TOP);
    hand_init(&h);
    feed(&h, 500, 3);                        /* beyond far: clamped to the top */
    CHECK_INT(FX_TO_PX(hand_target_y(&h, c)), PLAY_TOP);
    hand_init(&h);
    feed(&h, 200, 3);
    int mid = FX_TO_PX(hand_target_y(&h, c));
    int want = (BOTTOM_PX + PLAY_TOP) / 2;
    CHECK(mid >= want - 1 && mid <= want + 1);
}

static void test_bad_calibration(void)
{
    calib_t rev = { 300, 200 }, close = { 100, 150 }, ok = { 80, 320 };
    CHECK(!calib_valid(rev));
    CHECK(!calib_valid(close));
    CHECK(calib_valid(ok));
    CHECK_INT(calib_or_default(rev).near_mm, CAL_NEAR_MM);
    CHECK_INT(calib_or_default(rev).far_mm, CAL_FAR_MM);
    CHECK_INT(calib_or_default(ok).near_mm, 80);
    hand_t h;
    hand_init(&h);
    feed(&h, 50, 3);                         /* a bad calibration still steers right */
    CHECK_INT(FX_TO_PX(hand_target_y(&h, rev)), BOTTOM_PX);
}

int main(void)
{
    test_steady_and_spikes();
    test_jitter();
    test_out_of_range_is_no_hand();
    test_presence_timing();
    test_mapping();
    test_bad_calibration();
    return TEST_REPORT("test_hand");
}
