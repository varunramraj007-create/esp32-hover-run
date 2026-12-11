/* test_script.c - parsing the laptop player's hand scripts. */
#include "test_util.h"
#include "script.h"

static void test_parse_steps(void)
{
    step_t st[8];
    int n = script_parse("# warm up\n60 200\n30 -  # gone\n8 150 S\n1 - BM\n\n", st, 8);
    CHECK_INT(n, 4);
    CHECK_INT(st[0].ticks, 60);
    CHECK_INT(st[0].mm, 200);
    CHECK_INT(st[0].flags, 0);
    CHECK_INT(st[1].mm, -1);
    CHECK_INT(st[2].flags, SC_SWIPE);
    CHECK_INT(st[3].flags, SC_BOOT | SC_MOTION);
    CHECK_INT(script_total_ticks(st, n), 99);
    CHECK_INT(script_step_at(st, n, 0)->mm, 200);
    CHECK_INT(script_step_at(st, n, 59)->mm, 200);
    CHECK_INT(script_step_at(st, n, 60)->mm, -1);
    CHECK_INT(script_step_at(st, n, 98)->flags, SC_BOOT | SC_MOTION);
    CHECK(script_step_at(st, n, 99) == NULL);
}

static void test_errors_name_the_line(void)
{
    step_t st[2];
    CHECK_INT(script_parse("60 200\nabc 1\n", st, 2), -1);
    CHECK_INT(script_error_line(), 2);
    CHECK_INT(script_parse("0 200\n", st, 2), -1);
    CHECK_INT(script_error_line(), 1);
    CHECK_INT(script_parse("5 x\n", st, 2), -1);
    CHECK_INT(script_parse("5 20 Q\n", st, 2), -1);
    CHECK_INT(script_parse("5 99999\n", st, 2), -1);
    CHECK_INT(script_parse("1 -\n1 -\n1 -\n", st, 2), -1);    /* too many */
    CHECK_INT(script_error_line(), 3);
    CHECK_INT(script_load("/no/such/file.txt", st, 2), -1);
}

int main(void)
{
    test_parse_steps();
    test_errors_name_the_line();
    return TEST_REPORT("test_script");
}
