/**
 * @file  test_pl_byteorder_asserts.c
 * @brief The range asserts of the 24-bit puts. The case named by argv[1] passes a value just
 *        outside the range; CTest expects the assertion message (byteorder/CMakeLists.txt).
 *
 * A failed assert prints its message and calls abort(). CTest fails any test that ends by a
 * signal, whatever it printed, so SIGABRT ends the program with a normal exit here and CTest
 * judges by the message alone.
 */
#include "pl_byteorder.h"

#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void exit_on_abort(int sig)
{
    (void)sig;
    _Exit(0);
}

int main(int argc, char **argv)
{
    uint8_t     buf[3];
    const char *c = argc > 1 ? argv[1] : "";

    (void)signal(SIGABRT, exit_on_abort);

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
