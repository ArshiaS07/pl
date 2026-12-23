/**
 * @file  test_pl_cobs.c
 * @brief pl_cobs with fixed inputs: known encodings, the 254-byte block limit, buffer limits,
 *        invalid encodings, and a stream with errors in pieces of every size.
 */
#include "pl_check.h"
#include "pl_cobs.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define UNTOUCHED 0xA5u /* value of bytes that must not be written */

static_assert(PL_COBS_ENCODED_SIZE(0u) == 1u, "empty message");
static_assert(PL_COBS_ENCODED_SIZE(1u) == 2u, "one block");
static_assert(PL_COBS_ENCODED_SIZE(254u) == 255u, "one full block");
static_assert(PL_COBS_ENCODED_SIZE(255u) == 257u, "two blocks");
static_assert(PL_COBS_ENCODED_SIZE(508u) == 510u, "two full blocks");
static_assert(PL_COBS_ENCODED_SIZE(509u) == 512u, "three blocks");

typedef struct {
    const char *name;
    uint8_t     message[16];
    size_t      len;
    uint8_t     encoded[16];
    size_t      encoded_len;
} vector_t;

static const vector_t vectors[] = {
    /* Cheshire and Baker, figure 3 */
    {"figure 3",
     {0x45, 0x00, 0x00, 0x2C, 0x4C, 0x79, 0x00, 0x00, 0x40, 0x06, 0x4F, 0x37, 0x00},
     13u,
     {0x02, 0x45, 0x01, 0x04, 0x2C, 0x4C, 0x79, 0x01, 0x05, 0x40, 0x06, 0x4F, 0x37, 0x01},
     14u},
    {"empty", {0}, 0u, {0x01}, 1u},
    {"00", {0x00}, 1u, {0x01, 0x01}, 2u},
    {"00 00", {0x00, 0x00}, 2u, {0x01, 0x01, 0x01}, 3u},
    {"01", {0x01}, 1u, {0x02, 0x01}, 2u},
    {"FF", {0xFF}, 1u, {0x02, 0xFF}, 2u},
    {"11 00", {0x11, 0x00}, 2u, {0x02, 0x11, 0x01}, 3u},
    {"00 11", {0x00, 0x11}, 2u, {0x01, 0x02, 0x11}, 3u},
    {"11 22 00 33", {0x11, 0x22, 0x00, 0x33}, 4u, {0x03, 0x11, 0x22, 0x02, 0x33}, 5u},
};

#define VECTORS (sizeof vectors / sizeof vectors[0])

/* Decodes a complete message and checks it, with a buffer of the exact size and one byte less. */
static void check_decode(const uint8_t *encoded, size_t encoded_len, const uint8_t *message,
                         size_t len)
{
    static uint8_t out[600];
    size_t         decoded = UNTOUCHED;

    memset(out, UNTOUCHED, sizeof out);
    PL_CHECK_EQ(pl_cobs_decode(out, len, encoded, encoded_len, &decoded), PL_COBS_OK);
    PL_CHECK_EQ(decoded, len);
    PL_CHECK_MEM_EQ(out, message, len);
    PL_CHECK_EQ(out[len], UNTOUCHED);

    if (len > 0u) {
        memset(out, UNTOUCHED, sizeof out);
        PL_CHECK_EQ(pl_cobs_decode(out, len - 1u, encoded, encoded_len, &decoded),
                    PL_COBS_ERR_OVERFLOW);
        PL_CHECK_EQ(decoded, 0u);
        PL_CHECK_EQ(out[len - 1u], UNTOUCHED);
    }
}

/* Encodes a message and checks it, with a buffer of the exact size and of every smaller size. */
static void check_encode(const uint8_t *message, size_t len, const uint8_t *encoded,
                         size_t encoded_len)
{
    static uint8_t out[600];

    PL_CHECK(encoded_len <= PL_COBS_ENCODED_SIZE(len));
    memset(out, UNTOUCHED, sizeof out);
    PL_CHECK_EQ(pl_cobs_encode(out, encoded_len, message, len), encoded_len);
    PL_CHECK_MEM_EQ(out, encoded, encoded_len);
    PL_CHECK_EQ(out[encoded_len], UNTOUCHED);

    for (size_t size = 0; size < encoded_len; ++size) {
        memset(out, UNTOUCHED, sizeof out);
        PL_CHECK_EQ(pl_cobs_encode(out, size, message, len), 0u);
        PL_CHECK_EQ(out[size], UNTOUCHED);
    }
}

static void test_vectors(void)
{
    for (size_t i = 0; i < VECTORS; ++i) {
        const vector_t *v = &vectors[i];
        const int       failures = pl_check_failures;
        check_encode(v->message, v->len, v->encoded, v->encoded_len);
        check_decode(v->encoded, v->encoded_len, v->message, v->len);
        if (pl_check_failures != failures) {
            (void)fprintf(stderr, "  (vector %s)\n", v->name);
        }
    }
}

/* Messages without 0x00 around one and two full blocks, alone and followed by a 0x00. */
static void test_block_limit(void)
{
    static const size_t lengths[] = {253u, 254u, 255u, 507u, 508u, 509u};
    static uint8_t      message[600];
    static uint8_t      encoded[600];

    for (size_t k = 0; k < 2u * sizeof lengths / sizeof lengths[0]; ++k) {
        const size_t run = lengths[k / 2u];
        const bool   zero = k % 2u == 1u;
        const int    failures = pl_check_failures;
        size_t       len = 0u;
        size_t       encoded_len = 0u;

        while (len < run) {
            const size_t block = run - len < 254u ? run - len : 254u;
            encoded[encoded_len++] = (uint8_t)(block + 1u);
            for (size_t i = 0; i < block; ++i) {
                message[len] = (uint8_t)(1u + len % 255u);
                encoded[encoded_len++] = message[len++];
            }
        }
        if (zero) {
            /* After a full block the 0x00 needs a block of its own. */
            if (run % 254u == 0u) {
                encoded[encoded_len++] = 0x01u;
            }
            encoded[encoded_len++] = 0x01u;
            message[len++] = 0x00u;
        }
        check_encode(message, len, encoded, encoded_len);
        check_decode(encoded, encoded_len, message, len);
        if (pl_check_failures != failures) {
            (void)fprintf(stderr, "  (%u bytes%s)\n", (unsigned)run, zero ? " and 00" : "");
        }
    }
}

/* A full last block followed by an empty one: not generated, but valid. */
static void test_long_form(void)
{
    static uint8_t message[254];
    static uint8_t encoded[256];

    memset(message, 0x77, sizeof message);
    memset(encoded, 0x77, sizeof encoded);
    encoded[0] = 0xFFu;
    encoded[255] = 0x01u;
    check_decode(encoded, sizeof encoded, message, sizeof message);
}

static void test_in_parts(void)
{
    const vector_t   *v = &vectors[0];
    pl_cobs_encoder_t enc;
    uint8_t           out[16];

    for (size_t split = 0; split <= v->len; ++split) {
        memset(out, UNTOUCHED, sizeof out);
        pl_cobs_encoder_init(&enc, out, sizeof out);
        pl_cobs_encoder_write(&enc, v->message, split);
        pl_cobs_encoder_write(&enc, NULL, 0u);
        for (size_t i = split; i < v->len; ++i) {
            pl_cobs_encoder_put(&enc, v->message[i]);
        }
        PL_CHECK_EQ(pl_cobs_encoder_finish(&enc), v->encoded_len);
        PL_CHECK_MEM_EQ(out, v->encoded, v->encoded_len);
    }
}

/* After an overflow, data that would fit is not accepted, until the next message is started. */
static void test_encoder_overflow(void)
{
    static const uint8_t five[5] = {1u, 2u, 3u, 4u, 5u};
    pl_cobs_encoder_t    enc;
    uint8_t              out[4];

    pl_cobs_encoder_init(&enc, out, sizeof out);
    pl_cobs_encoder_write(&enc, five, sizeof five);
    pl_cobs_encoder_put(&enc, 0u);
    PL_CHECK_EQ(pl_cobs_encoder_finish(&enc), 0u);
    PL_CHECK_EQ(pl_cobs_encoder_finish(&enc), 0u);

    pl_cobs_encoder_init(&enc, out, sizeof out);
    pl_cobs_encoder_write(&enc, five, 3u);
    PL_CHECK_EQ(pl_cobs_encoder_finish(&enc), 4u);
}

static void test_malformed(void)
{
    static const struct {
        uint8_t bytes[4];
        size_t  len;
    } cases[] = {
        {{0}, 0u},                      /* no encoding is empty */
        {{0x00}, 1u},                   /* delimiter only */
        {{0x02}, 1u},                   /* block without its data */
        {{0x04, 0x11, 0x22}, 3u},       /* one byte missing */
        {{0xFF, 0x11}, 2u},             /* incomplete full block */
        {{0x02, 0x11, 0x00}, 3u},       /* delimiter after the message */
        {{0x03, 0x11, 0x00, 0x22}, 4u}, /* delimiter within the message */
        {{0x02, 0x11, 0x03, 0x22}, 4u}, /* second block incomplete */
    };
    uint8_t out[4];

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        size_t decoded = UNTOUCHED;
        PL_CHECK_EQ(pl_cobs_decode(out, sizeof out, cases[i].bytes, cases[i].len, &decoded),
                    PL_COBS_ERR_MALFORMED);
        PL_CHECK_EQ(decoded, 0u);
    }
    size_t decoded = UNTOUCHED;
    PL_CHECK_EQ(pl_cobs_decode(out, sizeof out, NULL, 0u, &decoded), PL_COBS_ERR_MALFORMED);
}

static void test_in_place(void)
{
    for (size_t i = 0; i < VECTORS; ++i) {
        const vector_t *v = &vectors[i];
        const size_t    offset = PL_COBS_ENCODED_SIZE(v->len) - v->len;
        uint8_t         buf[16];
        size_t          decoded = 0u;

        memcpy(buf + offset, v->message, v->len);
        PL_CHECK_EQ(pl_cobs_encode(buf, sizeof buf, buf + offset, v->len), v->encoded_len);
        PL_CHECK_MEM_EQ(buf, v->encoded, v->encoded_len);
        PL_CHECK_EQ(pl_cobs_decode(buf, sizeof buf, buf, v->encoded_len, &decoded), PL_COBS_OK);
        PL_CHECK_EQ(decoded, v->len);
        PL_CHECK_MEM_EQ(buf, v->message, v->len);
    }
}

/* Result of a stream: every message or error in order, and the input position after it. */
typedef struct {
    pl_cobs_status_t status;
    uint8_t          message[4];
    size_t           len;
    size_t           end;
} event_t;

typedef struct {
    const uint8_t *bytes;
    size_t         len;
    const event_t *events;
    size_t         count;
} stream_t;

static uint8_t stream_buf[5]; /* the decoder gets the first 4 bytes */

/* Decodes a stream in pieces of the given size and compares the events. */
static void check_stream(pl_cobs_decoder_t *dec, const stream_t *stream, size_t piece)
{
    size_t seen = 0u;
    size_t pos = 0u;

    while (pos < stream->len) {
        const size_t           rest = stream->len - pos;
        const size_t           n = rest < piece ? rest : piece;
        size_t                 used = 0u;
        const pl_cobs_status_t status = pl_cobs_decoder_write(dec, stream->bytes + pos, n, &used);
        pos += used;
        if (status == PL_COBS_PENDING) {
            PL_CHECK_EQ(used, n);
            continue;
        }
        PL_CHECK(seen < stream->count);
        if (seen < stream->count) {
            const event_t *e = &stream->events[seen];
            PL_CHECK_EQ(status, e->status);
            PL_CHECK_EQ(pos, e->end);
            if (status == PL_COBS_OK) {
                PL_CHECK_EQ(pl_cobs_decoder_len(dec), e->len);
                PL_CHECK_MEM_EQ(stream_buf, e->message, e->len);
            }
        }
        ++seen;
    }
    PL_CHECK_EQ(seen, stream->count);
}

static void test_stream(void)
{
    static const uint8_t bytes[] = {
        0x00, 0x00,                               /* delimiters only */
        0x03, 0x11, 0x22, 0x00,                   /* 11 22 */
        0x01, 0x00,                               /* empty message */
        0x00,                                     /* delimiter only */
        0x04, 0x11, 0x00,                         /* incomplete block */
        0x02, 0x33, 0x00,                         /* 33 */
        0x06, 0x01, 0x02, 0x03, 0x04, 0x05, 0x00, /* one byte too long */
        0x05, 0x01, 0x02, 0x03, 0x04, 0x00,       /* maximum size */
        0x04, 0x01, 0x02, 0x03, 0x01, 0x01, 0x00, /* too long by the 0x00 at the end */
        0x02, 0x44, 0x00,                         /* 44 */
        0x02, 0x55,                               /* not completed */
    };
    static const event_t events[] = {
        {PL_COBS_OK, {0x11, 0x22}, 2u, 6u},    {PL_COBS_OK, {0}, 0u, 8u},
        {PL_COBS_ERR_MALFORMED, {0}, 0u, 12u}, {PL_COBS_OK, {0x33}, 1u, 15u},
        {PL_COBS_ERR_OVERFLOW, {0}, 0u, 21u},  {PL_COBS_OK, {0x01, 0x02, 0x03, 0x04}, 4u, 28u},
        {PL_COBS_ERR_OVERFLOW, {0}, 0u, 34u},  {PL_COBS_OK, {0x44}, 1u, 38u},
    };
    static const stream_t stream = {bytes, sizeof bytes, events, sizeof events / sizeof events[0]};

    for (size_t piece = 1; piece <= stream.len; ++piece) {
        pl_cobs_decoder_t dec;
        const int         failures = pl_check_failures;
        stream_buf[4] = UNTOUCHED;
        pl_cobs_decoder_init(&dec, stream_buf, 4u);
        check_stream(&dec, &stream, piece);
        PL_CHECK_EQ(stream_buf[4], UNTOUCHED);
        if (pl_check_failures != failures) {
            (void)fprintf(stderr, "  (pieces of %u bytes)\n", (unsigned)piece);
        }
    }
}

/* Input before the next delimiter is discarded without a status, from every state. */
static void test_resync(void)
{
    static const uint8_t  bytes[] = {0x02, 0x11, 0x00, 0x03, 0x22, 0x33, 0x00};
    static const event_t  events[] = {{PL_COBS_OK, {0x22, 0x33}, 2u, 7u}};
    static const stream_t stream = {bytes, sizeof bytes, events, 1u};
    static const uint8_t  before[] = {0x03, 0x44, 0x55};

    for (size_t n = 0; n <= sizeof before; ++n) {
        pl_cobs_decoder_t dec;
        size_t            used = 0u;
        pl_cobs_decoder_init(&dec, stream_buf, 4u);
        PL_CHECK_EQ(pl_cobs_decoder_write(&dec, before, n, &used), PL_COBS_PENDING);
        pl_cobs_decoder_resync(&dec);
        check_stream(&dec, &stream, stream.len);
    }
}

/* Initialization discards the state of an incomplete message and of a resync. */
static void test_init_again(void)
{
    static const uint8_t incomplete[] = {0x03, 0x11};
    static const uint8_t message[] = {0x02, 0x22, 0x00};

    for (size_t resync = 0; resync < 2u; ++resync) {
        pl_cobs_decoder_t dec;
        size_t            used = 0u;
        pl_cobs_decoder_init(&dec, stream_buf, 4u);
        (void)pl_cobs_decoder_write(&dec, incomplete, sizeof incomplete, &used);
        if (resync == 1u) {
            pl_cobs_decoder_resync(&dec);
        }
        pl_cobs_decoder_init(&dec, stream_buf, 4u);
        PL_CHECK_EQ(pl_cobs_decoder_write(&dec, message, sizeof message, &used), PL_COBS_OK);
        PL_CHECK_EQ(pl_cobs_decoder_len(&dec), 1u);
        PL_CHECK_EQ(stream_buf[0], 0x22u);
    }
}

/* A message is kept by continuing with another buffer. */
static void test_change_buffer(void)
{
    static const uint8_t stream[] = {0x02, 0x11, 0x00, 0x02, 0x22, 0x00};
    uint8_t              bufs[2] = {0u, 0u};
    pl_cobs_decoder_t    dec;
    size_t               used = 0u;

    pl_cobs_decoder_init(&dec, &bufs[0], 1u);
    PL_CHECK_EQ(pl_cobs_decoder_write(&dec, stream, sizeof stream, &used), PL_COBS_OK);
    PL_CHECK_EQ(used, 3u);
    pl_cobs_decoder_init(&dec, &bufs[1], 1u);
    PL_CHECK_EQ(pl_cobs_decoder_write(&dec, stream + used, sizeof stream - used, &used),
                PL_COBS_OK);
    PL_CHECK_EQ(bufs[0], 0x11u);
    PL_CHECK_EQ(bufs[1], 0x22u);
}

/* Without input there is no status, and used is set. */
static void test_no_input(void)
{
    pl_cobs_decoder_t dec;
    uint8_t           buf[1];
    size_t            used = UNTOUCHED;

    pl_cobs_decoder_init(&dec, buf, sizeof buf);
    PL_CHECK_EQ(pl_cobs_decoder_write(&dec, NULL, 0u, &used), PL_COBS_PENDING);
    PL_CHECK_EQ(used, 0u);
}

int main(void)
{
    test_vectors();
    test_block_limit();
    test_long_form();
    test_in_parts();
    test_encoder_overflow();
    test_malformed();
    test_in_place();
    test_stream();
    test_resync();
    test_init_again();
    test_change_buffer();
    test_no_input();
    return PL_CHECK_RESULT();
}
