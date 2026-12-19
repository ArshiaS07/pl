/**
 * @file  test_pl_ringbuf.c
 * @brief pl_ringbuf from one context: empty and full, order, bytes and blocks, the indices
 *        passing the end of the storage and wrapping through SIZE_MAX, and the bytes around the
 *        storage left alone.
 */
#include "pl_check.h"
#include "pl_ringbuf.h"

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CAPACITY   8u
#define GUARD      4u    /* bytes checked on each side of the storage */
#define GUARD_BYTE 0xA5u /* their value */
#define UNTOUCHED  0x5Au /* in a variable that a failed get must leave alone */

static uint8_t memory[GUARD + CAPACITY + GUARD];

/*
 * An empty ring on the middle of memory, with both indices at start. Moving both together keeps
 * the ring empty; the tests use it to start where the indices wrap through SIZE_MAX.
 */
static void setup(pl_ringbuf_t *rb, size_t start)
{
    memset(memory, GUARD_BYTE, sizeof memory);
    pl_ringbuf_init(rb, memory + GUARD, CAPACITY);
    atomic_store(&rb->head, start);
    atomic_store(&rb->tail, start);
}

static void check_guards(void)
{
    for (size_t i = 0; i < GUARD; ++i) {
        PL_CHECK_EQ(memory[i], GUARD_BYTE);
        PL_CHECK_EQ(memory[GUARD + CAPACITY + i], GUARD_BYTE);
    }
}

static void test_empty(size_t start)
{
    pl_ringbuf_t rb;
    uint8_t      byte = UNTOUCHED;

    setup(&rb, start);
    PL_CHECK_EQ(pl_ringbuf_capacity(&rb), CAPACITY);
    PL_CHECK_EQ(pl_ringbuf_count(&rb), 0u);
    PL_CHECK_EQ(pl_ringbuf_space(&rb), CAPACITY);
    PL_CHECK(!pl_ringbuf_get(&rb, &byte));
    PL_CHECK_EQ(byte, UNTOUCHED);
}

static void test_fill_and_drain(size_t start)
{
    pl_ringbuf_t rb;
    uint8_t      byte = 0u;

    setup(&rb, start);
    for (size_t i = 0; i < CAPACITY; ++i) {
        PL_CHECK(pl_ringbuf_put(&rb, (uint8_t)(0x10u + i)));
        PL_CHECK_EQ(pl_ringbuf_count(&rb), i + 1u);
        PL_CHECK_EQ(pl_ringbuf_space(&rb), CAPACITY - i - 1u);
    }
    PL_CHECK(!pl_ringbuf_put(&rb, 0xEEu));
    PL_CHECK_EQ(pl_ringbuf_count(&rb), CAPACITY);

    for (size_t i = 0; i < CAPACITY; ++i) {
        PL_CHECK(pl_ringbuf_get(&rb, &byte));
        PL_CHECK_EQ(byte, 0x10u + i);
        PL_CHECK_EQ(pl_ringbuf_count(&rb), CAPACITY - i - 1u);
    }
    byte = UNTOUCHED;
    PL_CHECK(!pl_ringbuf_get(&rb, &byte));
    PL_CHECK_EQ(byte, UNTOUCHED);
    check_guards();
}

/* Bursts of five in and five out: 50 bytes through 8, passing the end of the storage 6 times. */
static void test_storage_wrap(size_t start)
{
    const size_t burst = 5u;
    const size_t rounds = 10u;
    pl_ringbuf_t rb;
    uint8_t      next_in = 0u;
    uint8_t      next_out = 0u;
    uint8_t      byte = 0u;

    setup(&rb, start);
    for (size_t r = 0; r < rounds; ++r) {
        for (size_t k = 0; k < burst; ++k) {
            PL_CHECK(pl_ringbuf_put(&rb, next_in++));
        }
        for (size_t k = 0; k < burst; ++k) {
            PL_CHECK(pl_ringbuf_get(&rb, &byte));
            PL_CHECK_EQ(byte, next_out++);
        }
    }
    PL_CHECK_EQ(pl_ringbuf_count(&rb), 0u);
    check_guards();
}

/* in[i] = first + i. */
static void fill_pattern(uint8_t *in, size_t len, uint8_t first)
{
    for (size_t i = 0; i < len; ++i) {
        in[i] = (uint8_t)(first + i);
    }
}

static void test_write_read(size_t start)
{
    pl_ringbuf_t rb;
    uint8_t      in[CAPACITY + 2u];
    uint8_t      out[CAPACITY + 2u];

    fill_pattern(in, sizeof in, 0x20u);
    memset(out, 0, sizeof out);
    setup(&rb, start);

    PL_CHECK_EQ(pl_ringbuf_write(&rb, in, 5u), 5u);
    PL_CHECK_EQ(pl_ringbuf_write(&rb, in + 5, 5u), CAPACITY - 5u); /* the rest fits partly */
    PL_CHECK_EQ(pl_ringbuf_write(&rb, in, 1u), 0u);
    PL_CHECK_EQ(pl_ringbuf_write(&rb, NULL, 0u), 0u);

    PL_CHECK_EQ(pl_ringbuf_read(&rb, out, 2u), 2u);
    PL_CHECK_EQ(pl_ringbuf_read(&rb, out + 2, sizeof out - 2u), CAPACITY - 2u);
    PL_CHECK_MEM_EQ(out, in, CAPACITY);
    PL_CHECK_EQ(pl_ringbuf_read(&rb, out, 1u), 0u);
    PL_CHECK_EQ(pl_ringbuf_read(&rb, NULL, 0u), 0u);
    check_guards();
}

static void test_write_all(size_t start)
{
    pl_ringbuf_t rb;
    uint8_t      in[CAPACITY];
    uint8_t      out[CAPACITY];

    fill_pattern(in, sizeof in, 0x30u);
    memset(out, 0, sizeof out);
    setup(&rb, start);

    PL_CHECK(pl_ringbuf_write_all(&rb, in, 6u));
    PL_CHECK(!pl_ringbuf_write_all(&rb, in + 6, 3u));
    PL_CHECK_EQ(pl_ringbuf_count(&rb), 6u);
    PL_CHECK(pl_ringbuf_write_all(&rb, in + 6, 2u));
    PL_CHECK(pl_ringbuf_write_all(&rb, NULL, 0u));

    PL_CHECK_EQ(pl_ringbuf_read(&rb, out, sizeof out), CAPACITY);
    PL_CHECK_MEM_EQ(out, in, CAPACITY);
    check_guards();
}

static void test_capacity_one(void)
{
    pl_ringbuf_t rb;
    uint8_t      storage[1];
    uint8_t      byte = 0u;

    pl_ringbuf_init(&rb, storage, sizeof storage);
    PL_CHECK_EQ(pl_ringbuf_capacity(&rb), 1u);
    PL_CHECK(pl_ringbuf_put(&rb, 0x42u));
    PL_CHECK(!pl_ringbuf_put(&rb, 0x43u));
    PL_CHECK(pl_ringbuf_get(&rb, &byte));
    PL_CHECK_EQ(byte, 0x42u);
    PL_CHECK(!pl_ringbuf_get(&rb, &byte));
}

int main(void)
{
    static const struct {
        size_t      start;
        const char *name;
    } starts[] = {{0u, "from 0"}, {SIZE_MAX - 2u, "through SIZE_MAX"}};

    for (size_t i = 0; i < sizeof starts / sizeof starts[0]; ++i) {
        const int failures = pl_check_failures;
        test_empty(starts[i].start);
        test_fill_and_drain(starts[i].start);
        test_storage_wrap(starts[i].start);
        test_write_read(starts[i].start);
        test_write_all(starts[i].start);
        if (pl_check_failures != failures) {
            (void)fprintf(stderr, "  (indices %s)\n", starts[i].name);
        }
    }
    test_capacity_one();
    return PL_CHECK_RESULT();
}
