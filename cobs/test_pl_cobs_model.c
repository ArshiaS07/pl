/**
 * @file  test_pl_cobs_model.c
 * @brief pl_cobs against a reference model, with random messages and random streams.
 *
 * The model works on whole messages, block by block, as the encoding is defined; pl_cobs works byte
 * by byte. The input comes from xorshift32 with a fixed seed, so every target runs the same
 * sequence.
 */
#include "pl_check.h"
#include "pl_cobs.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MESSAGES    1000ul
#define STREAMS     1000ul
#define MESSAGE_MAX 600u /* more than two full blocks */
#define STREAM_MAX  400u
#define ENCODED_MAX PL_COBS_ENCODED_SIZE(MESSAGE_MAX)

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

/*
 * Random data of one of four kinds: any byte; no 0x00, for full blocks; one 0x00 in 256, for blocks
 * of all lengths; mostly 0x00 and small codes.
 */
static void random_fill(uint8_t *dst, size_t len)
{
    const uint32_t kind = random_next() % 4u;

    for (size_t i = 0; i < len; ++i) {
        const uint32_t r = random_next();
        const uint8_t  nonzero = (uint8_t)(1u + (r >> 8) % 255u);
        switch (kind) {
        case 0:
            dst[i] = (uint8_t)(r >> 8);
            break;
        case 1:
            dst[i] = nonzero;
            break;
        case 2:
            dst[i] = r % 256u == 0u ? 0u : nonzero;
            break;
        default:
            dst[i] = (uint8_t)((r >> 8) % 4u);
            break;
        }
    }
}

/* Encodes block by block. dst holds PL_COBS_ENCODED_SIZE(len) bytes. */
static size_t model_encode(uint8_t *dst, const uint8_t *src, size_t len)
{
    size_t out = 0u;
    size_t pos = 0u;

    for (;;) {
        size_t run = 0u;
        while (pos + run < len && run < 254u && src[pos + run] != 0u) {
            ++run;
        }
        dst[out] = (uint8_t)(run + 1u);
        memcpy(dst + out + 1u, src + pos, run);
        out += run + 1u;
        pos += run;
        if (pos == len) {
            return out;
        }
        if (run < 254u) {
            ++pos; /* the 0x00 that ended the run */
        }
    }
}

/* Decodes one message without delimiter, len > 0. dst holds len bytes. */
static pl_cobs_status_t model_decode(uint8_t *dst, size_t size, const uint8_t *src, size_t len,
                                     size_t *decoded)
{
    size_t out = 0u;
    size_t pos = 0u;
    bool   complete = true;

    while (pos < len) {
        const size_t code = src[pos];
        const size_t rest = len - pos - 1u;
        const size_t run = code - 1u < rest ? code - 1u : rest;
        complete = run == code - 1u;
        memcpy(dst + out, src + pos + 1u, run);
        out += run;
        pos += run + 1u;
        if (pos < len && code != 255u) {
            dst[out++] = 0u;
        }
    }
    *decoded = out;
    if (out > size) {
        return PL_COBS_ERR_OVERFLOW;
    }
    return complete ? PL_COBS_OK : PL_COBS_ERR_MALFORMED;
}

static void check_message(void)
{
    static uint8_t message[MESSAGE_MAX];
    static uint8_t expected[ENCODED_MAX];
    static uint8_t buf[ENCODED_MAX];
    const size_t   len = random_upto(MESSAGE_MAX);
    const size_t   offset = PL_COBS_ENCODED_SIZE(len) - len;
    size_t         decoded = 0u;

    random_fill(message, len);
    const size_t encoded_len = model_encode(expected, message, len);

    /* In parts */
    const size_t      split = random_upto(len);
    pl_cobs_encoder_t enc;
    pl_cobs_encoder_init(&enc, buf, encoded_len);
    pl_cobs_encoder_write(&enc, message, split);
    pl_cobs_encoder_write(&enc, message + split, len - split);
    PL_CHECK_EQ(pl_cobs_encoder_finish(&enc), encoded_len);
    PL_CHECK_MEM_EQ(buf, expected, encoded_len);

    /* One byte too small */
    PL_CHECK_EQ(pl_cobs_encode(buf, encoded_len - 1u, message, len), 0u);

    /* In place, both directions */
    memcpy(buf + offset, message, len);
    PL_CHECK_EQ(pl_cobs_encode(buf, sizeof buf, buf + offset, len), encoded_len);
    PL_CHECK_MEM_EQ(buf, expected, encoded_len);
    PL_CHECK_EQ(pl_cobs_decode(buf, len, buf, encoded_len, &decoded), PL_COBS_OK);
    PL_CHECK_EQ(decoded, len);
    PL_CHECK_MEM_EQ(buf, message, len);
}

/* A random stream, most of it invalid, in pieces of random size into a buffer of random size. */
static void check_stream(void)
{
    static uint8_t    stream[STREAM_MAX + 1u];
    static uint8_t    expected[STREAM_MAX];
    static uint8_t    buf[STREAM_MAX];
    const size_t      len = random_upto(STREAM_MAX) + 1u;
    const size_t      size = random_upto(random_upto(STREAM_MAX));
    size_t            start = 0u; /* of the current message */
    size_t            pos = 0u;
    size_t            piece = 0u; /* rest of the current piece */
    pl_cobs_decoder_t dec;

    random_fill(stream, len - 1u);
    stream[len - 1u] = PL_COBS_DELIMITER;
    pl_cobs_decoder_init(&dec, buf, size);

    while (start < len) {
        size_t           stop = start;           /* the next delimiter */
        pl_cobs_status_t want = PL_COBS_PENDING; /* consecutive delimiters: no status */
        pl_cobs_status_t got = PL_COBS_PENDING;
        size_t           decoded = 0u;

        while (stream[stop] != PL_COBS_DELIMITER) {
            ++stop;
        }
        if (stop > start) {
            want = model_decode(expected, size, stream + start, stop - start, &decoded);
        }
        while (pos <= stop) {
            size_t used = 0u;
            if (piece == 0u) {
                piece = random_upto(30u);
            }
            const size_t           n = piece < stop + 1u - pos ? piece : stop + 1u - pos;
            const pl_cobs_status_t status = pl_cobs_decoder_write(&dec, stream + pos, n, &used);
            pos += used;
            piece -= used;
            if (status != PL_COBS_PENDING) {
                PL_CHECK_EQ(got, PL_COBS_PENDING); /* one status per message */
                got = status;
            } else {
                PL_CHECK_EQ(used, n);
            }
        }
        PL_CHECK_EQ(got, want);
        if (got == PL_COBS_OK && want == PL_COBS_OK) {
            PL_CHECK_EQ(pl_cobs_decoder_len(&dec), decoded);
            PL_CHECK_MEM_EQ(buf, expected, decoded);
        }
        start = stop + 1u;
    }
}

int main(void)
{
    for (unsigned long i = 0; i < MESSAGES + STREAMS; ++i) {
        const int failures = pl_check_failures;
        if (i < MESSAGES) {
            check_message();
        } else {
            check_stream();
        }
        if (pl_check_failures != failures) {
            (void)fprintf(stderr, "  (iteration %lu)\n", i);
            break;
        }
    }
    return PL_CHECK_RESULT();
}
