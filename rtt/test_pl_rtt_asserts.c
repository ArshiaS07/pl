/**
 * @file  test_pl_rtt_asserts.c
 * @brief The asserts of pl_rtt. The case named by argv[1] passes one invalid argument; the test
 *        passes when the assert fires (pl_add_assert_test).
 */
#include "pl_check.h"
#include "pl_rtt.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    static unsigned char buffer[8];
    const char          *name = argc > 1 ? argv[1] : "";

    pl_check_expect_assert();
    if (strcmp(name, "init_null_buffer") == 0) {
        pl_rtt_init(NULL, sizeof buffer);
    } else if (strcmp(name, "init_size_1") == 0) {
        pl_rtt_init(buffer, 1u);
    } else if (strcmp(name, "init_size_too_large") == 0) {
        /* 0 if size_t has the size of unsigned */
        pl_rtt_init(buffer, (size_t)UINT_MAX + 1u);
    } else if (strcmp(name, "write_all_null_src") == 0) {
        pl_rtt_init(buffer, sizeof buffer);
        (void)pl_rtt_write_all(NULL, 1u);
    }
    (void)puts("no assertion fired");
    return 1;
}
