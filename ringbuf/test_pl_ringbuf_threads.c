/**
 * @file  test_pl_ringbuf_threads.c
 * @brief pl_ringbuf between two threads: a producer passes a counting sequence through a small
 *        ring with every producer function in turn, and a consumer takes it with every consumer
 *        function in turn and checks that no byte is lost, repeated or out of order.
 *
 * The ring is small against the sequence, so it runs full and empty many times. Under
 * ThreadSanitizer (the host-tsan preset) a missing acquire or release shows as a data race on
 * the storage. Host only: POSIX threads.
 */
#include "pl_check.h"
#include "pl_ringbuf.h"

#include <pthread.h>
#include <sched.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CAPACITY 64u
#define TOTAL    1000000ul /* bytes passed */
#define CHUNK    24u       /* the longest block per call */

static uint8_t      storage[CAPACITY];
static pl_ringbuf_t ring;

/* Written by the consumer thread; read by main after joining it. */
static unsigned long received;
static unsigned long mismatches;

static void *producer(void *arg)
{
    unsigned long sent = 0u;
    unsigned      turn = 0u;
    uint8_t       block[CHUNK];

    (void)arg;
    while (sent < TOTAL) {
        /* Blocks of 1 to CHUNK bytes, the length changing with each byte sent. */
        const unsigned long left = TOTAL - sent;
        const size_t        want = (size_t)(left < 1u + sent % CHUNK ? left : 1u + sent % CHUNK);
        uint8_t            *dst = NULL;
        size_t              n = 0u;

        for (size_t i = 0; i < want; ++i) {
            block[i] = (uint8_t)(sent + i);
        }
        switch (turn++ % 4u) {
        case 0u:
            n = pl_ringbuf_put(&ring, block[0]) ? 1u : 0u;
            break;
        case 1u:
            n = pl_ringbuf_write(&ring, block, want);
            break;
        case 2u:
            n = pl_ringbuf_write_all(&ring, block, want) ? want : 0u;
            break;
        default:
            n = pl_ringbuf_reserve(&ring, &dst);
            n = n < want ? n : want;
            (void)memcpy(dst, block, n);
            pl_ringbuf_commit(&ring, n);
            break;
        }
        sent += n;
        if (n == 0u) {
            (void)sched_yield();
        }
    }
    return NULL;
}

static void check_byte(uint8_t byte)
{
    if (byte != (uint8_t)received && mismatches++ == 0u) {
        (void)fprintf(stderr, "byte %lu is %u, expected %u\n", received, (unsigned)byte,
                      (unsigned)(uint8_t)received);
    }
    ++received;
}

static void *consumer(void *arg)
{
    unsigned turn = 0u;
    uint8_t  block[CHUNK];

    (void)arg;
    while (received < TOTAL) {
        const uint8_t *src = NULL;
        size_t         n = 0u;

        switch (turn++ % 3u) {
        case 0u:
            n = pl_ringbuf_get(&ring, block) ? 1u : 0u;
            break;
        case 1u:
            n = pl_ringbuf_read(&ring, block, sizeof block);
            break;
        default:
            n = pl_ringbuf_peek(&ring, &src);
            n = n < sizeof block ? n : sizeof block;
            (void)memcpy(block, src, n);
            pl_ringbuf_consume(&ring, n);
            break;
        }
        for (size_t i = 0; i < n; ++i) {
            check_byte(block[i]);
        }
        if (n == 0u) {
            (void)sched_yield();
        }
    }
    return NULL;
}

int main(void)
{
    pthread_t producer_thread;
    pthread_t consumer_thread;

    pl_ringbuf_init(&ring, storage, sizeof storage);
    if (pthread_create(&consumer_thread, NULL, consumer, NULL) != 0 ||
        pthread_create(&producer_thread, NULL, producer, NULL) != 0) {
        (void)fputs("pthread_create failed\n", stderr);
        return 1;
    }
    PL_CHECK_EQ(pthread_join(producer_thread, NULL), 0);
    PL_CHECK_EQ(pthread_join(consumer_thread, NULL), 0);

    PL_CHECK_EQ(received, TOTAL);
    PL_CHECK_EQ(mismatches, 0u);
    PL_CHECK_EQ(pl_ringbuf_count(&ring), 0u);
    return PL_CHECK_RESULT();
}
