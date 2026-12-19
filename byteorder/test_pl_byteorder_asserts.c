/**
 * @file  test_pl_byteorder_asserts.c
 * @brief The range asserts of the 24-bit puts. The case named by argv[1] passes a value just
 *        outside the range; the test passes when the assert fires (pl_add_assert_test).
 */
#include "pl_byteorder.h"
#include "pl_check.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    uint8_t     buf[3];
    const char *c = argc > 1 ? argv[1] : "";

    pl_check_expect_assert();

    if (strcmp(c, "u24le_above") == 0) {
        pl_byteorder_put_u24le(buf, 0x1000000u);
    } else if (strcmp(c, "u24be_above") == 0) {
        pl_byteorder_put_u24be(buf, 0x1000000u);
    } else if (strcmp(c, "i24le_above") == 0) {
        pl_byteorder_put_i24le(buf, 8388608);
    } else if (strcmp(c, "i24le_below") == 0) {
        pl_byteorder_put_i24le(buf, -8388609);
    } else if (strcmp(c, "i24be_above") == 0) {
        pl_byteorder_put_i24be(buf, 8388608);
    } else if (strcmp(c, "i24be_below") == 0) {
        pl_byteorder_put_i24be(buf, -8388609);
    }
    (void)puts("no assertion fired");
    return 1;
}
