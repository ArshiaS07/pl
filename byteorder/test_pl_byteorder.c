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

static void test_get_signed(void)
{
    static const uint8_t min16le[] = {0x00, 0x80}, min16be[] = {0x80, 0x00};
    static const uint8_t max16be[] = {0x7F, 0xFF},
                         ones[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    PL_CHECK_EQ(pl_byteorder_get_i16le(min16le), INT16_MIN);
    PL_CHECK_EQ(pl_byteorder_get_i16be(min16be), INT16_MIN);
    PL_CHECK_EQ(pl_byteorder_get_i16be(max16be), INT16_MAX);
    PL_CHECK_EQ(pl_byteorder_get_i16le(ones), -1);

    static const uint8_t min24le[] = {0x00, 0x00, 0x80}, min24be[] = {0x80, 0x00, 0x00};
    static const uint8_t max24le[] = {0xFF, 0xFF, 0x7F}, max24be[] = {0x7F, 0xFF, 0xFF};
    static const uint8_t one24be[] = {0x00, 0x00, 0x01};
    PL_CHECK_EQ(pl_byteorder_get_i24le(min24le), -8388608);
    PL_CHECK_EQ(pl_byteorder_get_i24be(min24be), -8388608);
    PL_CHECK_EQ(pl_byteorder_get_i24le(max24le), 8388607);
    PL_CHECK_EQ(pl_byteorder_get_i24be(max24be), 8388607);
    PL_CHECK_EQ(pl_byteorder_get_i24be(one24be), 1);
    PL_CHECK_EQ(pl_byteorder_get_i24le(ones), -1);
    PL_CHECK_EQ(pl_byteorder_get_i24be(ones), -1);

    static const uint8_t min32le[] = {0x00, 0x00, 0x00, 0x80}, min32be[] = {0x80, 0x00, 0x00, 0x00};
    PL_CHECK_EQ(pl_byteorder_get_i32le(min32le), INT32_MIN);
    PL_CHECK_EQ(pl_byteorder_get_i32be(min32be), INT32_MIN);
    PL_CHECK_EQ(pl_byteorder_get_i32be(ones), -1);

    static const uint8_t min64le[] = {0, 0, 0, 0, 0, 0, 0, 0x80},
                         min64be[] = {0x80, 0, 0, 0, 0, 0, 0, 0};
    PL_CHECK_EQ(pl_byteorder_get_i64le(min64le), INT64_MIN);
    PL_CHECK_EQ(pl_byteorder_get_i64be(min64be), INT64_MIN);
    PL_CHECK_EQ(pl_byteorder_get_i64le(ones), -1);
}

static void test_put_signed(void)
{
    uint8_t buf[10];

    static const uint8_t i16be[] = {GUARD, 0xFF, 0xFE, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_i16be(&buf[1], -2);
    PL_CHECK_MEM_EQ(buf, i16be, sizeof i16be);

    static const uint8_t i24le[] = {GUARD, 0x00, 0x00, 0x80, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_i24le(&buf[1], -8388608);
    PL_CHECK_MEM_EQ(buf, i24le, sizeof i24le);

    static const uint8_t i24be[] = {GUARD, 0xFF, 0xFF, 0xFF, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_i24be(&buf[1], -1);
    PL_CHECK_MEM_EQ(buf, i24be, sizeof i24be);

    static const uint8_t i32le[] = {GUARD, 0x00, 0x00, 0x00, 0x80, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_i32le(&buf[1], INT32_MIN);
    PL_CHECK_MEM_EQ(buf, i32le, sizeof i32le);

    static const uint8_t i64be[] = {GUARD, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_i64be(&buf[1], -2);
    PL_CHECK_MEM_EQ(buf, i64be, sizeof i64be);
}

static void test_round_trip_signed(void)
{
    static const int64_t values[] = {INT64_MIN, INT32_MIN, -8388608, INT16_MIN, -1,       0,
                                     1,         INT16_MAX, 8388607,  INT32_MAX, INT64_MAX};
    uint8_t              b[9];

    for (size_t i = 0; i < sizeof values / sizeof values[0]; ++i) {
        const int64_t v = values[i];

        if (v >= INT16_MIN && v <= INT16_MAX) {
            pl_byteorder_put_i16le(&b[1], (int16_t)v);
            PL_CHECK_EQ(pl_byteorder_get_i16le(&b[1]), v);
            pl_byteorder_put_i16be(&b[1], (int16_t)v);
            PL_CHECK_EQ(pl_byteorder_get_i16be(&b[1]), v);
        }
        if (v >= -8388608 && v <= 8388607) {
            pl_byteorder_put_i24le(&b[1], (int32_t)v);
            PL_CHECK_EQ(pl_byteorder_get_i24le(&b[1]), v);
            pl_byteorder_put_i24be(&b[1], (int32_t)v);
            PL_CHECK_EQ(pl_byteorder_get_i24be(&b[1]), v);
        }
        if (v >= INT32_MIN && v <= INT32_MAX) {
            pl_byteorder_put_i32le(&b[1], (int32_t)v);
            PL_CHECK_EQ(pl_byteorder_get_i32le(&b[1]), v);
            pl_byteorder_put_i32be(&b[1], (int32_t)v);
            PL_CHECK_EQ(pl_byteorder_get_i32be(&b[1]), v);
        }
        pl_byteorder_put_i64le(&b[1], v);
        PL_CHECK_EQ(pl_byteorder_get_i64le(&b[1]), v);
        pl_byteorder_put_i64be(&b[1], v);
        PL_CHECK_EQ(pl_byteorder_get_i64be(&b[1]), v);
    }
}

static uint32_t bits_f32(float f)
{
    uint32_t u;
    memcpy(&u, &f, sizeof u);
    return u;
}

/* Floats are compared by bit pattern: -0.0 equals 0.0 and a NaN equals nothing as values. */
static void test_float32(void)
{
    static const uint8_t one_be[] = {0x3F, 0x80, 0x00, 0x00}, one_le[] = {0x00, 0x00, 0x80, 0x3F};
    PL_CHECK_EQ(bits_f32(pl_byteorder_get_f32be(one_be)), 0x3F800000u);
    PL_CHECK_EQ(bits_f32(pl_byteorder_get_f32le(one_le)), 0x3F800000u);
    PL_CHECK(pl_byteorder_get_f32be(one_be) == 1.0f);

    uint8_t buf[6];

    static const uint8_t neg_zero_le[] = {GUARD, 0x00, 0x00, 0x00, 0x80, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_f32le(&buf[1], -0.0f);
    PL_CHECK_MEM_EQ(buf, neg_zero_le, sizeof neg_zero_le);

    static const uint8_t neg_two_be[] = {GUARD, 0xC0, 0x00, 0x00, 0x00, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_f32be(&buf[1], -2.0f);
    PL_CHECK_MEM_EQ(buf, neg_two_be, sizeof neg_two_be);

    /* A quiet NaN with a payload. A signaling NaN is not used: some ABIs quiet it when a float
     * is returned in a register. */
    static const uint8_t nan_be[] = {0x7F, 0xC1, 0x23, 0x45};
    uint8_t              out[4];
    pl_byteorder_put_f32be(out, pl_byteorder_get_f32be(nan_be));
    PL_CHECK_MEM_EQ(out, nan_be, sizeof nan_be);
}

#if PL_BYTEORDER_HAS_F64

static uint64_t bits_f64(double d)
{
    uint64_t u;
    memcpy(&u, &d, sizeof u);
    return u;
}

static void test_float64(void)
{
    static const uint8_t one_be[] = {0x3F, 0xF0, 0, 0, 0, 0, 0, 0};
    static const uint8_t one_le[] = {0, 0, 0, 0, 0, 0, 0xF0, 0x3F};
    PL_CHECK_EQ(bits_f64(pl_byteorder_get_f64be(one_be)), 0x3FF0000000000000u);
    PL_CHECK_EQ(bits_f64(pl_byteorder_get_f64le(one_le)), 0x3FF0000000000000u);

    uint8_t buf[10];

    static const uint8_t neg_zero_be[] = {GUARD, 0x80, 0, 0, 0, 0, 0, 0, 0, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_f64be(&buf[1], -0.0);
    PL_CHECK_MEM_EQ(buf, neg_zero_be, sizeof neg_zero_be);

    static const uint8_t pi_le[] = {GUARD, 0x18, 0x2D, 0x44, 0x54, 0xFB, 0x21, 0x09, 0x40, GUARD};
    memset(buf, GUARD, sizeof buf);
    pl_byteorder_put_f64le(&buf[1], 3.141592653589793);
    PL_CHECK_MEM_EQ(buf, pi_le, sizeof pi_le);

    static const uint8_t nan_le[] = {0x34, 0x12, 0, 0, 0, 0, 0xF8, 0x7F};
    uint8_t              out[8];
    pl_byteorder_put_f64le(out, pl_byteorder_get_f64le(nan_le));
    PL_CHECK_MEM_EQ(out, nan_le, sizeof nan_le);
}

#endif

int main(void)
{
    test_get_unsigned();
    test_put_unsigned();
    test_round_trip_unsigned();
    test_get_signed();
    test_put_signed();
    test_round_trip_signed();
    test_float32();
#if PL_BYTEORDER_HAS_F64
    test_float64();
#endif
    return PL_CHECK_RESULT();
}
