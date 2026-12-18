/**
 * @file  test_pl_check.c
 * @brief pl_check.h counts failed checks and turns them into a failing result.
 *
 * The three failures below are deliberate and print to stderr; the test passes when exactly
 * those three are counted.
 */
#include "pl_check.h"

int main(void)
{
    static const unsigned char a[3] = {0x01, 0x02, 0x03};
    static const unsigned char b[3] = {0x01, 0x02, 0x04};

    PL_CHECK(1 == 2);
    PL_CHECK_EQ(2 + 2, 5);
    PL_CHECK_MEM_EQ(a, b, sizeof a);

    PL_CHECK(1 == 1);
    PL_CHECK_EQ(0xFFFFu, 65535u);
    PL_CHECK_MEM_EQ(a, a, sizeof a);

    return (pl_check_failures == 3 && PL_CHECK_RESULT() == 1) ? 0 : 1;
}
