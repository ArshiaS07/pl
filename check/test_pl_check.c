/**
 * @file  test_pl_check.c
 * @brief pl_check.h counts failed checks and turns them into a failing result.
 *
 * The two failures below are deliberate and print to stderr; the test passes when exactly
 * those two are counted.
 */
#include "pl_check.h"

int main(void)
{
    PL_CHECK(1 == 2);
    PL_CHECK_EQ(2 + 2, 5);
    PL_CHECK(1 == 1);
    PL_CHECK_EQ(0xFFFFu, 65535u);

    return (pl_check_failures == 2 && PL_CHECK_RESULT() == 1) ? 0 : 1;
}
