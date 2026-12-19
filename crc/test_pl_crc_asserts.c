/**
 * @file  test_pl_crc_asserts.c
 * @brief The asserts of pl_crc. The case named by argv[1] breaks one rule of a valid model or
 *        of the data; the test passes when the assert fires (pl_add_assert_test).
 */
#include "pl_check.h"
#include "pl_crc.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    const char    *c = argc > 1 ? argv[1] : "";
    pl_crc_model_t m = {16, 0x8005u, 0xFFFFu, true, true, 0x0000u}; /* CRC-16/MODBUS */

    pl_check_expect_assert();

    if (strcmp(c, "width_0") == 0) {
        m.width = 0u;
    } else if (strcmp(c, "width_33") == 0) {
        m.width = 33u;
    } else if (strcmp(c, "poly_wide") == 0) {
        m.poly = 0x18005u;
    } else if (strcmp(c, "init_wide") == 0) {
        m.init = 0x1FFFFu;
    } else if (strcmp(c, "xorout_wide") == 0) {
        m.xorout = 0x10000u;
    }

    if (strcmp(c, "null_model") == 0) {
        (void)pl_crc_init(NULL);
    } else if (strcmp(c, "null_data") == 0) {
        (void)pl_crc_update(&m, pl_crc_init(&m), NULL, 1u);
    } else {
        (void)pl_crc_init(&m);
    }
    (void)puts("no assertion fired");
    return 1;
}
