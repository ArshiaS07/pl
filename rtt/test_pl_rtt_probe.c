/**
 * @file  test_pl_rtt_probe.c
 * @brief pl_rtt with the debug probe, on a target. The program writes more lines than the ring
 *        holds and waits for space, so that the probe has to read all of them. CTest checks the
 *        lines that the probe prints.
 */
#include "pl_check.h"
#include "pl_rtt.h"
#include "test_pl_rtt_reader.h"

#include <stdio.h>

enum { LINES = 300 };

/* Number of attempts, several seconds at 16 MHz. */
#define ATTEMPTS 5000000ul

static unsigned char buffer[256];

static bool write_line(const char *line, size_t len)
{
    for (unsigned long i = 0; i < ATTEMPTS; ++i) {
        if (pl_rtt_write_all(line, len)) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    char          line[32];
    unsigned long i = 0u;

    pl_rtt_init(buffer, sizeof buffer);
    for (int n = 0; n <= LINES; ++n) {
        const int len =
            snprintf(line, sizeof line, n < LINES ? "rtt line %d\n" : "rtt end %d\n", n);

        PL_CHECK(len > 0 && write_line(line, (size_t)len));
    }
    while (reader_control.up.read != reader_control.up.write && i < ATTEMPTS) {
        ++i;
    }
    PL_CHECK_EQ(reader_control.up.read, reader_control.up.write);
    return PL_CHECK_RESULT();
}
