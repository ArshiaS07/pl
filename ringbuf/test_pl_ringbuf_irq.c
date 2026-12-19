/**
 * @file  test_pl_ringbuf_irq.c
 * @brief pl_ringbuf between a timer interrupt and the main loop, on a target. On one ring the
 *        interrupt produces and the main loop consumes, on the other the reverse. Each producer
 *        passes a counting sequence with every function of its role in turn, and each consumer
 *        checks that no byte is lost, repeated or out of order.
 *
 * Every 1024 bytes it receives, the main loop waits until the interrupt has filled its ring, so
 * that the interrupt's writes meet a full ring too. The indices start 1000 bytes short of
 * SIZE_MAX, so they wrap during the run. Needs the periodic interrupt of the target's test
 * support (test_tick.h, from embedded-tools).
 */
#include "pl_check.h"
#include "pl_ringbuf.h"
#include "test_tick.h"

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define CAPACITY 32u
#define TOTAL    30000ul /* bytes each way */
#define BURST    7u      /* the longest block per call */
/* A period the handler fits in at -O0: on the AVR at 16 MHz it takes 2300 to 4900 of the 16000
 * cycles, leaving most of the time to the main loop. */
#define RATE_HZ     1000u
#define PAUSE_EVERY 1024ul
#define START       (SIZE_MAX - 1000u)

static uint8_t      to_main_storage[CAPACITY];
static uint8_t      from_main_storage[CAPACITY];
static pl_ringbuf_t to_main;   /* the interrupt produces, the main loop consumes */
static pl_ringbuf_t from_main; /* the main loop produces, the interrupt consumes */

/* Written by the interrupt; read by the main loop only after tools_test_tick_stop(). */
static uint32_t isr_sent;
static uint32_t isr_received;
static uint32_t isr_mismatches;
static unsigned isr_turn;

/*
 * Producer: passes the next bytes of the sequence, after the first sent, with the function
 * chosen by turn. Returns how many.
 */
static size_t produce(pl_ringbuf_t *rb, uint32_t sent, unsigned turn)
{
    const uint32_t left = TOTAL - sent;
    const uint32_t burst = 1u + sent % BURST;
    const size_t   want = (size_t)(left < burst ? left : burst);
    uint8_t        block[BURST];
    uint8_t       *dst = NULL;
    size_t         n = 0u;

    if (want == 0u) {
        return 0u;
    }
    for (size_t i = 0; i < want; ++i) {
        block[i] = (uint8_t)(sent + i);
    }
    switch (turn % 4u) {
    case 0u:
        n = pl_ringbuf_put(rb, block[0]) ? 1u : 0u;
        break;
    case 1u:
        n = pl_ringbuf_write(rb, block, want);
        break;
    case 2u:
        n = pl_ringbuf_write_all(rb, block, want) ? want : 0u;
        break;
    default:
        n = pl_ringbuf_reserve(rb, &dst);
        n = n < want ? n : want;
        (void)memcpy(dst, block, n);
        pl_ringbuf_commit(rb, n);
        break;
    }
    return n;
}

/*
 * Consumer: takes bytes with the function chosen by turn and counts those that differ from the
 * sequence, after the first received. Returns how many it took.
 */
static size_t consume(pl_ringbuf_t *rb, uint32_t received, uint32_t *mismatches, unsigned turn)
{
    uint8_t        block[BURST];
    const uint8_t *src = NULL;
    size_t         n = 0u;

    switch (turn % 3u) {
    case 0u:
        n = pl_ringbuf_get(rb, block) ? 1u : 0u;
        break;
    case 1u:
        n = pl_ringbuf_read(rb, block, sizeof block);
        break;
    default:
        n = pl_ringbuf_peek(rb, &src);
        n = n < sizeof block ? n : sizeof block;
        (void)memcpy(block, src, n);
        pl_ringbuf_consume(rb, n);
        break;
    }
    for (size_t i = 0; i < n; ++i) {
        if (block[i] != (uint8_t)(received + i)) {
            ++*mismatches;
        }
    }
    return n;
}

static void tick(void)
{
    isr_sent += produce(&to_main, isr_sent, isr_turn);
    isr_received += consume(&from_main, isr_received, &isr_mismatches, isr_turn);
    ++isr_turn;
}

int main(void)
{
    uint32_t main_sent = 0u;
    uint32_t main_received = 0u;
    uint32_t main_mismatches = 0u;
    uint32_t next_pause = 0u;
    unsigned turn = 0u;

    pl_ringbuf_init(&to_main, to_main_storage, sizeof to_main_storage);
    pl_ringbuf_init(&from_main, from_main_storage, sizeof from_main_storage);
    atomic_store(&to_main.head, START);
    atomic_store(&to_main.tail, START);
    atomic_store(&from_main.head, START);
    atomic_store(&from_main.tail, START);

    tools_test_tick_start(RATE_HZ, tick);
    while (main_received < TOTAL || main_sent < TOTAL || pl_ringbuf_count(&from_main) != 0u) {
        main_received += consume(&to_main, main_received, &main_mismatches, turn);
        main_sent += produce(&from_main, main_sent, turn);
        ++turn;
        if (main_received >= next_pause) {
            /* Until the interrupt has filled to_main, or has nothing left to send. */
            while (pl_ringbuf_space(&to_main) != 0u &&
                   main_received + pl_ringbuf_count(&to_main) < TOTAL) {
            }
            next_pause += PAUSE_EVERY;
        }
    }
    tools_test_tick_stop();

    PL_CHECK_EQ(main_received, TOTAL);
    PL_CHECK_EQ(main_mismatches, 0u);
    PL_CHECK_EQ(isr_sent, TOTAL);
    PL_CHECK_EQ(isr_received, TOTAL);
    PL_CHECK_EQ(isr_mismatches, 0u);
    return PL_CHECK_RESULT();
}
