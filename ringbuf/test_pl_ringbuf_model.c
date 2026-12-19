/**
 * @file  test_pl_ringbuf_model.c
 * @brief pl_ringbuf against a reference model: a long run of random operations, each checked for
 *        its result, the bytes it moved, and the count and space after it.
 *
 * The model is a plain array kept in order and shifted down on every read: slow, and too simple
 * to get wrong. The operations come from xorshift32 with a fixed seed, so every target runs the
 * same sequence. The indices start 1000 bytes short of their wrap through SIZE_MAX; with a
 * 16-bit size_t (AVR) they wrap several times during the run.
 */
#include "pl_check.h"
#include "pl_ringbuf.h"

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CAPACITY   16u
#define OPERATIONS 100000ul
#define MAX_LEN    (CAPACITY + 3u) /* the longest block asked for, more than a full ring */
#define START      (SIZE_MAX - 1000u)

enum { OP_PUT, OP_GET, OP_WRITE, OP_WRITE_ALL, OP_READ, OP_RESERVE_COMMIT, OP_PEEK_CONSUME, OPS };

typedef struct {
    uint8_t bytes[CAPACITY]; /* oldest first */
    size_t  count;
} model_t;

/*
 * xorshift32: G. Marsaglia, "Xorshift RNGs", Journal of Statistical Software 8(14), 2003, with
 * the paper's shifts 13, 17, 5 and its seed.
 */
static uint32_t random_state = 2463534242u;

static uint32_t random_next(void)
{
    uint32_t x = random_state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    random_state = x;
    return x;
}

/* A number from 0 to max. */
static size_t random_upto(size_t max)
{
    return (size_t)(random_next() % ((uint32_t)max + 1u));
}

static size_t model_push(model_t *m, const uint8_t *src, size_t len)
{
    const size_t space = CAPACITY - m->count;
    const size_t n = len < space ? len : space;

    (void)memcpy(m->bytes + m->count, src, n);
    m->count += n;
    return n;
}

static size_t model_pop(model_t *m, uint8_t *dst, size_t len)
{
    const size_t n = len < m->count ? len : m->count;

    (void)memcpy(dst, m->bytes, n);
    (void)memmove(m->bytes, m->bytes + n, m->count - n);
    m->count -= n;
    return n;
}

static void step(pl_ringbuf_t *rb, model_t *m, int op)
{
    const size_t len = random_upto(MAX_LEN);
    uint8_t      in[MAX_LEN];
    uint8_t      out[MAX_LEN];
    uint8_t      expected[MAX_LEN];

    for (size_t i = 0; i < len; ++i) {
        in[i] = (uint8_t)random_next();
    }

    switch (op) {
    case OP_PUT: {
        const uint8_t byte = (uint8_t)random_next();
        PL_CHECK_EQ(pl_ringbuf_put(rb, byte), model_push(m, &byte, 1u) == 1u);
        break;
    }
    case OP_GET: {
        uint8_t    byte = 0u;
        uint8_t    want = 0u;
        const bool any = model_pop(m, &want, 1u) == 1u;
        PL_CHECK_EQ(pl_ringbuf_get(rb, &byte), any);
        if (any) {
            PL_CHECK_EQ(byte, want);
        }
        break;
    }
    case OP_WRITE:
        PL_CHECK_EQ(pl_ringbuf_write(rb, in, len), model_push(m, in, len));
        break;
    case OP_WRITE_ALL: {
        const bool fits = len <= CAPACITY - m->count;
        PL_CHECK_EQ(pl_ringbuf_write_all(rb, in, len), fits);
        if (fits) {
            (void)model_push(m, in, len);
        }
        break;
    }
    case OP_READ: {
        const size_t n = model_pop(m, expected, len);
        PL_CHECK_EQ(pl_ringbuf_read(rb, out, len), n);
        PL_CHECK_MEM_EQ(out, expected, n);
        break;
    }
    case OP_RESERVE_COMMIT: {
        uint8_t     *dst = NULL;
        const size_t region = pl_ringbuf_reserve(rb, &dst);
        const size_t n = random_upto(region < len ? region : len);
        PL_CHECK(region <= CAPACITY - m->count);
        PL_CHECK(region > 0u || m->count == CAPACITY); /* a region whenever there is space */
        (void)memcpy(dst, in, n);
        pl_ringbuf_commit(rb, n);
        (void)model_push(m, in, n);
        break;
    }
    case OP_PEEK_CONSUME: {
        const uint8_t *src = NULL;
        const size_t   run = pl_ringbuf_peek(rb, &src);
        const size_t   n = random_upto(run);
        PL_CHECK(run <= m->count);
        PL_CHECK(run > 0u || m->count == 0u); /* a run whenever there is data */
        PL_CHECK_MEM_EQ(src, m->bytes, run);
        pl_ringbuf_consume(rb, n);
        (void)model_pop(m, expected, n);
        break;
    }
    default:
        break;
    }
    PL_CHECK_EQ(pl_ringbuf_count(rb), m->count);
    PL_CHECK_EQ(pl_ringbuf_space(rb), CAPACITY - m->count);
}

int main(void)
{
    static uint8_t storage[CAPACITY];
    pl_ringbuf_t   rb;
    model_t        m = {{0}, 0u};

    pl_ringbuf_init(&rb, storage, sizeof storage);
    atomic_store(&rb.head, START);
    atomic_store(&rb.tail, START);

    for (unsigned long i = 0; i < OPERATIONS; ++i) {
        const int failures = pl_check_failures;
        const int op = (int)(random_next() % OPS);
        step(&rb, &m, op);
        if (pl_check_failures != failures) {
            (void)fprintf(stderr, "  (operation %lu, kind %d)\n", i, op);
            break;
        }
    }
    return PL_CHECK_RESULT();
}
