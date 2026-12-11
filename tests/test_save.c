/* test_save.c - save data survives power cycles and rejects junk. */
#include "test_util.h"
#include "save.h"
#include "tuning.h"

static save_t sample(void)
{
    save_t s;
    save_defaults(&s);
    save_record(&s, 900);
    save_record(&s, 1200);
    save_record(&s, 300);
    s.sound_on = 0;
    s.hum_on = 1;
    s.brightness = 2;
    s.calib = (calib_t){ 80, 320 };
    return s;
}

static int same(const save_t *a, const save_t *b)
{
    return memcmp(a->top, b->top, sizeof a->top) == 0 && a->best == b->best &&
           a->sound_on == b->sound_on && a->hum_on == b->hum_on &&
           a->brightness == b->brightness && a->calib.near_mm == b->calib.near_mm &&
           a->calib.far_mm == b->calib.far_mm;
}

static void test_defaults(void)
{
    save_t s;
    save_defaults(&s);
    CHECK_INT(s.best, 0);
    CHECK_INT(s.sound_on, 1);
    CHECK_INT(s.hum_on, 0);
    CHECK_INT(s.brightness, 3);
    CHECK_INT(s.calib.near_mm, CAL_NEAR_MM);
    CHECK_INT(s.calib.far_mm, CAL_FAR_MM);
}

static void test_round_trip(void)
{
    save_t a = sample(), b;
    uint8_t buf[SAVE_BYTES];
    save_encode(&a, buf);
    CHECK_INT(save_decode(buf, sizeof buf, &b), 1);
    CHECK(same(&a, &b));
}

static void test_junk_gives_defaults(void)
{
    save_t def, out, a = sample();
    save_defaults(&def);
    uint8_t buf[SAVE_BYTES], junk[SAVE_BYTES];

    memset(junk, 0, sizeof junk);
    CHECK_INT(save_decode(junk, sizeof junk, &out), 0);
    CHECK(same(&out, &def));
    memset(junk, 0xFF, sizeof junk);
    CHECK_INT(save_decode(junk, sizeof junk, &out), 0);
    CHECK(same(&out, &def));

    save_encode(&a, buf);
    CHECK_INT(save_decode(buf, SAVE_BYTES - 1, &out), 0);       /* truncated */
    CHECK_INT(save_decode(NULL, SAVE_BYTES, &out), 0);
    memcpy(junk, buf, sizeof buf);
    junk[0] = 'G';                                               /* other game */
    CHECK_INT(save_decode(junk, sizeof junk, &out), 0);
    memcpy(junk, buf, sizeof buf);
    junk[4] = 2;                                                 /* other version */
    CHECK_INT(save_decode(junk, sizeof junk, &out), 0);
    memcpy(junk, buf, sizeof buf);
    junk[12] ^= 1;                                               /* bad CRC */
    CHECK_INT(save_decode(junk, sizeof junk, &out), 0);
    CHECK(same(&out, &def));
}

static void test_bad_calibration_alone_is_replaced(void)
{
    save_t a = sample(), out;
    a.calib = (calib_t){ 300, 200 };
    uint8_t buf[SAVE_BYTES];
    save_encode(&a, buf);
    CHECK_INT(save_decode(buf, sizeof buf, &out), 1);
    CHECK_INT(out.calib.near_mm, CAL_NEAR_MM);
    CHECK_INT(out.calib.far_mm, CAL_FAR_MM);
    CHECK_INT(out.best, 1200);
    CHECK_INT(out.brightness, 2);
}

static void test_record_ranks(void)
{
    save_t s;
    save_defaults(&s);
    CHECK_INT(save_record(&s, 0), -1);
    CHECK_INT(save_record(&s, 500), 0);
    CHECK_INT(save_record(&s, 700), 0);
    CHECK_INT(save_record(&s, 600), 1);
    CHECK_INT(save_record(&s, 100), 3);
    CHECK_INT(save_record(&s, 200), 3);
    CHECK_INT(save_record(&s, 50), -1);       /* sixth: dropped */
    CHECK_INT(save_record(&s, 150), 4);
    CHECK_INT(s.best, 700);
    CHECK_INT(s.top[0], 700);
    CHECK_INT(s.top[4], 150);
}

int main(void)
{
    test_defaults();
    test_round_trip();
    test_junk_gives_defaults();
    test_bad_calibration_alone_is_replaced();
    test_record_ranks();
    return TEST_REPORT("test_save");
}
