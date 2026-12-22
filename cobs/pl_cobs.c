/**
 * @file  pl_cobs.c
 * @brief COBS encoder and decoder.
 */
#include "pl_cobs.h"

#include <assert.h>

/** Code of a block of 254 data bytes, which is not followed by a 0x00 in the message. */
#define CODE_FULL 0xFFu

/** Reserves the code of the next block. It is written when the block is closed. */
static void block_open(pl_cobs_encoder_t *enc)
{
    if (enc->len == enc->size) {
        enc->overflow = true;
        return;
    }
    enc->code = enc->len;
    ++enc->len;
}

/** Writes the code of the open block. */
static void block_close(pl_cobs_encoder_t *enc)
{
    enc->buf[enc->code] = (uint8_t)(enc->len - enc->code);
}

void pl_cobs_encoder_init(pl_cobs_encoder_t *enc, void *buf, size_t size)
{
    assert(enc != NULL);
    assert(buf != NULL);

    enc->buf = (uint8_t *)buf;
    enc->size = size;
    enc->len = 0u;
    enc->code = 0u;
    enc->overflow = false;
    block_open(enc);
}

void pl_cobs_encoder_put(pl_cobs_encoder_t *enc, uint8_t byte)
{
    assert(enc != NULL);

    /* A full block is closed when more data follows, not when it becomes full: shortest form. */
    if (!enc->overflow && enc->len - enc->code == CODE_FULL) {
        block_close(enc);
        block_open(enc);
    }
    if (enc->overflow) {
        return;
    }
    if (byte == 0u) {
        block_close(enc);
        block_open(enc);
    } else if (enc->len == enc->size) {
        enc->overflow = true;
    } else {
        enc->buf[enc->len] = byte;
        ++enc->len;
    }
}

void pl_cobs_encoder_write(pl_cobs_encoder_t *enc, const void *src, size_t len)
{
    assert(enc != NULL);
    assert(src != NULL || len == 0u);

    const uint8_t *bytes = (const uint8_t *)src;

    for (size_t i = 0; i < len; ++i) {
        pl_cobs_encoder_put(enc, bytes[i]);
    }
}

size_t pl_cobs_encoder_finish(pl_cobs_encoder_t *enc)
{
    assert(enc != NULL);

    if (enc->overflow) {
        return 0u;
    }
    block_close(enc);
    return enc->len;
}

size_t pl_cobs_encode(void *dst, size_t size, const void *src, size_t len)
{
    pl_cobs_encoder_t enc;

    pl_cobs_encoder_init(&enc, dst, size);
    pl_cobs_encoder_write(&enc, src, len);
    return pl_cobs_encoder_finish(&enc);
}

void pl_cobs_decoder_init(pl_cobs_decoder_t *dec, void *buf, size_t size)
{
    assert(dec != NULL);
    assert(buf != NULL);

    dec->buf = (uint8_t *)buf;
    dec->size = size;
    dec->len = 0u;
    dec->code = 0u;
    dec->left = 0u;
    dec->skip = false;
}

void pl_cobs_decoder_resync(pl_cobs_decoder_t *dec)
{
    assert(dec != NULL);

    dec->code = 0u;
    dec->skip = true;
}

size_t pl_cobs_decoder_len(const pl_cobs_decoder_t *dec)
{
    assert(dec != NULL);

    return dec->len;
}

/** Appends a byte to the decoded message. */
static pl_cobs_result_t append(pl_cobs_decoder_t *dec, uint8_t byte)
{
    if (dec->len == dec->size) {
        pl_cobs_decoder_resync(dec);
        return PL_COBS_ERR_OVERFLOW;
    }
    dec->buf[dec->len] = byte;
    ++dec->len;
    return PL_COBS_PENDING;
}

pl_cobs_result_t pl_cobs_decoder_put(pl_cobs_decoder_t *dec, uint8_t byte)
{
    assert(dec != NULL);

    const uint8_t previous = dec->code;

    if (byte == PL_COBS_DELIMITER) {
        const bool complete = dec->left == 0u;
        dec->code = 0u;
        dec->left = 0u;
        dec->skip = false;
        if (previous == 0u) {
            return PL_COBS_PENDING;
        }
        return complete ? PL_COBS_OK : PL_COBS_ERR_MALFORMED;
    }
    if (dec->skip) {
        return PL_COBS_PENDING;
    }
    if (dec->left > 0u) {
        --dec->left;
        return append(dec, byte);
    }

    /* The byte is the code of the next block. The 0x00 after the previous block is part of the
     * message only now that another block follows. */
    dec->code = byte;
    dec->left = (uint8_t)(byte - 1u);
    if (previous == 0u) {
        dec->len = 0u;
        return PL_COBS_PENDING;
    }
    return previous == CODE_FULL ? PL_COBS_PENDING : append(dec, 0u);
}

pl_cobs_result_t pl_cobs_decoder_write(pl_cobs_decoder_t *dec, const void *src, size_t len,
                                       size_t *used)
{
    assert(dec != NULL);
    assert(src != NULL || len == 0u);
    assert(used != NULL);

    const uint8_t   *bytes = (const uint8_t *)src;
    pl_cobs_result_t result = PL_COBS_PENDING;
    size_t           i = 0u;

    while (i < len && result == PL_COBS_PENDING) {
        result = pl_cobs_decoder_put(dec, bytes[i]);
        ++i;
    }
    *used = i;
    return result;
}

pl_cobs_result_t pl_cobs_decode(void *dst, size_t size, const void *src, size_t len,
                                size_t *decoded)
{
    assert(src != NULL || len == 0u);
    assert(decoded != NULL);

    const uint8_t    *bytes = (const uint8_t *)src;
    pl_cobs_decoder_t dec;

    *decoded = 0u;
    pl_cobs_decoder_init(&dec, dst, size);
    for (size_t i = 0; i < len; ++i) {
        if (bytes[i] == PL_COBS_DELIMITER) {
            return PL_COBS_ERR_MALFORMED;
        }
        if (pl_cobs_decoder_put(&dec, bytes[i]) == PL_COBS_ERR_OVERFLOW) {
            return PL_COBS_ERR_OVERFLOW;
        }
    }
    if (pl_cobs_decoder_put(&dec, PL_COBS_DELIMITER) != PL_COBS_OK) {
        return PL_COBS_ERR_MALFORMED;
    }
    *decoded = dec.len;
    return PL_COBS_OK;
}
