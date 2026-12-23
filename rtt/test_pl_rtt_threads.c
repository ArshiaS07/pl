/**
 * @file  test_pl_rtt_threads.c
 * @brief pl_rtt with the simulated probe in a second thread, which checks that no byte is lost,
 *        repeated or out of order. Host only: POSIX threads.
 */
#include "pl_check.h"
#include "pl_rtt.h"
#include "test_pl_rtt_reader.h"

#include <pthread.h>
#include <sched.h>
#include <stdint.h>

#define TOTAL   1000000ul /* bytes passed */
#define LONGEST 24u

static unsigned char buffer[61]; /* not a power of two */

/* Written by the probe thread, read by main after joining it. */
static unsigned long received;
static unsigned long mismatches;

static void *probe(void *arg)
{
    (void)arg;
    while (received < TOTAL) {
        char         block[32];
        const size_t n = reader_read(block, sizeof block);

        for (size_t i = 0; i < n; ++i) {
            mismatches += (uint8_t)block[i] != (uint8_t)(received % 251u);
            ++received;
        }
        if (n == 0u) {
            (void)sched_yield();
        }
    }
    return NULL;
}

int main(void)
{
    pthread_t     thread;
    unsigned long sent = 0u;

    pl_rtt_init(buffer, sizeof buffer);
    if (pthread_create(&thread, NULL, probe, NULL) != 0) {
        (void)fputs("pthread_create failed\n", stderr);
        return 1;
    }
    while (sent < TOTAL) {
        uint8_t             block[LONGEST];
        const unsigned long left = TOTAL - sent;
        const size_t        len = left < LONGEST ? left : 1u + sent % LONGEST;

        for (size_t i = 0; i < len; ++i) {
            block[i] = (uint8_t)((sent + i) % 251u);
        }
        if (pl_rtt_write_all(block, len)) {
            sent += len;
        } else {
            (void)sched_yield();
        }
    }
    PL_CHECK_EQ(pthread_join(thread, NULL), 0);
    PL_CHECK_EQ(received, TOTAL);
    PL_CHECK_EQ(mismatches, 0u);
    return PL_CHECK_RESULT();
}
