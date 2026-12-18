/**
 * @file  test_pl_byteorder.c
 * @brief pl_byteorder: known byte patterns, writes of exactly the value's width, and round
 *        trips through put and get. Every access starts at an odd offset.
 */
#include "pl_byteorder.h"
#include "pl_check.h"

#include <stdint.h>
#include <string.h>

/* 01 02 ... 08 after one byte of padding. */
static const uint8_t rising[9] = {0xAA, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};

/* The top bit set in every byte: a byte shifted as int instead of the value's unsigned type
 * overflows on these, which UBSan reports. */
static const uint8_t high[9] = {0xAA, 0xFF, 0xFE, 0xFD, 0xFC, 0xFB, 0xFA, 0xF9, 0xF8};

/* A put goes to offset 1 of a buffer filled with GUARD, so a write outside its width shows. */
#define GUARD 0xEE

static void test_get_unsigned(void)
{
    const uint8_t *r = &rising[1];
    PL_CHECK_EQ(pl_byteorder_get_u16le(r), 0x0201u);
    PL_CHECK_EQ(pl_byteorder_get_u16be(r), 0x0102u);
    PL_CHECK_EQ(pl_byteorder_get_u24le(r), 0x030201u);
    PL_CHECK_EQ(pl_byteorder_get_u24be(r), 0x010203u);
    PL_CHECK_EQ(pl_byteorder_get_u32le(r), 0x04030201u);
    PL_CHECK_EQ(pl_byteorder_get_u32be(r), 0x01020304u);
    PL_CHECK_EQ(pl_byteorder_get_u64le(r), 0x0807060504030201u);
    PL_CHECK_EQ(pl_byteorder_get_u64be(r), 0x0102030405060708u);

    const uint8_t *h = &high[1];
    PL_CHECK_EQ(pl_byteorder_get_u16le(h), 0xFEFFu);
    PL_CHECK_EQ(pl_byteorder_get_u16be(h), 0xFFFEu);
    PL_CHECK_EQ(pl_byteorder_get_u24le(h), 0xFDFEFFu);
    PL_CHECK_EQ(pl_byteorder_get_u24be(h), 0xFFFEFDu);
    PL_CHECK_EQ(pl_byteorder_get_u32le(h), 0xFCFDFEFFu);
    PL_CHECK_EQ(pl_byteorder_get_u32be(h), 0xFFFEFDFCu);
    PL_CHECK_EQ(pl_byteorder_get_u64le(h), 0xF8F9FAFBFCFDFEFFu);
    PL_CHECK_EQ(pl_byteorder_get_u64be(h), 0xFFFEFDFCFBFAF9F8u);
}

static void test_put_unsigned(void)
{
    uint8_t buf[10];

    static const uint8_t u16le[] = {GUARD, 0x01, 0x02, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_u16le(&buf[1], 0x0201u);
    PL_CHECK_MEM_EQ(buf, u16le, sizeof u16le);

    static const uint8_t u16be[] = {GUARD, 0x01, 0x02, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_u16be(&buf[1], 0x0102u);
    PL_CHECK_MEM_EQ(buf, u16be, sizeof u16be);

    static const uint8_t u24le[] = {GUARD, 0x01, 0x02, 0x03, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_u24le(&buf[1], 0x030201u);
    PL_CHECK_MEM_EQ(buf, u24le, sizeof u24le);

    static const uint8_t u24be[] = {GUARD, 0x01, 0x02, 0x03, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_u24be(&buf[1], 0x010203u);
    PL_CHECK_MEM_EQ(buf, u24be, sizeof u24be);

    static const uint8_t u32le[] = {GUARD, 0x01, 0x02, 0x03, 0x04, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_u32le(&buf[1], 0x04030201u);
    PL_CHECK_MEM_EQ(buf, u32le, sizeof u32le);

    static const uint8_t u32be[] = {GUARD, 0x01, 0x02, 0x03, 0x04, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_u32be(&buf[1], 0x01020304u);
    PL_CHECK_MEM_EQ(buf, u32be, sizeof u32be);

    static const uint8_t u64le[] = {GUARD, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_u64le(&buf[1], 0x0807060504030201u);
    PL_CHECK_MEM_EQ(buf, u64le, sizeof u64le);

    static const uint8_t u64be[] = {GUARD, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_u64be(&buf[1], 0x0102030405060708u);
    PL_CHECK_MEM_EQ(buf, u64be, sizeof u64be);
}

static void test_round_trip_unsigned(void)
{
    static const uint64_t values[] = {
        0x0u,        0x1u,        0x7Fu,       0x80u,
        0xFFu,       0x100u,      0x7FFFu,     0x8000u,
        0xFFFFu,     0x7FFFFFu,   0x800000u,   0xFFFFFFu,
        0x7FFFFFFFu, 0x80000000u, 0xFFFFFFFFu, 0x0123456789ABCDEFu,
        UINT64_MAX,
    };
    uint8_t b[9];

    for (size_t i = 0; i < sizeof values / sizeof values[0]; ++i) {
        const uint16_t v16 = (uint16_t)values[i];
        const uint32_t v24 = (uint32_t)(values[i] & 0xFFFFFFu);
        const uint32_t v32 = (uint32_t)values[i];
        const uint64_t v64 = values[i];

        pl_byteorder_put_u16le(&b[1], v16);
        PL_CHECK_EQ(pl_byteorder_get_u16le(&b[1]), v16);
        pl_byteorder_put_u16be(&b[1], v16);
        PL_CHECK_EQ(pl_byteorder_get_u16be(&b[1]), v16);

        pl_byteorder_put_u24le(&b[1], v24);
        PL_CHECK_EQ(pl_byteorder_get_u24le(&b[1]), v24);
        pl_byteorder_put_u24be(&b[1], v24);
        PL_CHECK_EQ(pl_byteorder_get_u24be(&b[1]), v24);

        pl_byteorder_put_u32le(&b[1], v32);
        PL_CHECK_EQ(pl_byteorder_get_u32le(&b[1]), v32);
        pl_byteorder_put_u32be(&b[1], v32);
        PL_CHECK_EQ(pl_byteorder_get_u32be(&b[1]), v32);

        pl_byteorder_put_u64le(&b[1], v64);
        PL_CHECK_EQ(pl_byteorder_get_u64le(&b[1]), v64);
        pl_byteorder_put_u64be(&b[1], v64);
        PL_CHECK_EQ(pl_byteorder_get_u64be(&b[1]), v64);
    }
}

int main(void)
{
    test_get_unsigned();
    test_put_unsigned();
    test_round_trip_unsigned();
    return PL_CHECK_RESULT();
}
