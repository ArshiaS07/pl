/**
 * @file  pl_byteorder.h
 * @brief Values in byte buffers, in a given byte order, at any alignment.
 *
 * A get reads bytes and returns the value they hold; a put writes a value as bytes. The byte
 * order in a name (le, be) is the order of the bytes in the buffer, whatever the host's own
 * order:
 *
 *   bytes 03 E8:  pl_byteorder_get_u16be -> 1000,  pl_byteorder_get_u16le -> 59395
 *   pl_byteorder_put_u16be(p, 1000) writes 03 E8
 *
 * Names are pl_byteorder_<get|put>_<type><width><le|be>:
 *
 *   type   u  unsigned                 widths 16, 24, 32, 64
 *          i  signed, two's complement widths 16, 24, 32, 64
 *          f  IEEE 754 binary float    widths 32, 64
 *
 * A 24-bit value travels in a uint32_t or int32_t; a signed one is sign-extended from bit 23.
 * The f64 functions exist only where double is IEEE 754 binary64 (PL_BYTEORDER_HAS_F64 is 1);
 * on AVR double is 32 bits and they are absent.
 *
 * Bytes are assembled with shifts, so the buffer needs no alignment. Each byte is widened to
 * the value's unsigned type before it is shifted: a uint8_t would otherwise be promoted to
 * int, and on AVR, where int is 16 bits, 0xFF << 8 already overflows it. On targets with
 * unaligned access the compiler turns a get into one load (Cortex-M4: ldr, plus rev for big
 * endian) and, from -O2, a put into one store; at -Os, GCC 14 keeps a put's byte stores.
 *
 * p must not be NULL.
 */
#ifndef PL_BYTEORDER_H
#define PL_BYTEORDER_H

#include <assert.h>
#include <float.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

static_assert(sizeof(float) == 4 && FLT_MANT_DIG == 24 && FLT_MAX_EXP == 128,
              "pl_byteorder: float must be IEEE 754 binary32");

#if DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024
#define PL_BYTEORDER_HAS_F64 1
#else
#define PL_BYTEORDER_HAS_F64 0
#endif

/* -------------------------------------------------------------------------------------------
 * Unsigned, 16 bits
 * ------------------------------------------------------------------------------------------- */

/** Reads p[0..1] as a little-endian 16-bit value. */
static inline uint16_t pl_byteorder_get_u16le(const uint8_t *p)
{
    assert(p != NULL);
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

/** Reads p[0..1] as a big-endian 16-bit value. */
static inline uint16_t pl_byteorder_get_u16be(const uint8_t *p)
{
    assert(p != NULL);
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

/** Writes v to p[0..1], little-endian. */
static inline void pl_byteorder_put_u16le(uint8_t *p, uint16_t v)
{
    assert(p != NULL);
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

/** Writes v to p[0..1], big-endian. */
static inline void pl_byteorder_put_u16be(uint8_t *p, uint16_t v)
{
    assert(p != NULL);
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

/* -------------------------------------------------------------------------------------------
 * Unsigned, 24 bits, in the low bits of a uint32_t
 * ------------------------------------------------------------------------------------------- */

/** Reads p[0..2] as a little-endian 24-bit value. */
static inline uint32_t pl_byteorder_get_u24le(const uint8_t *p)
{
    assert(p != NULL);
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16);
}

/** Reads p[0..2] as a big-endian 24-bit value. */
static inline uint32_t pl_byteorder_get_u24be(const uint8_t *p)
{
    assert(p != NULL);
    return ((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 8) | (uint32_t)p[2];
}

/** Writes v to p[0..2], little-endian. v must fit in 24 bits. */
static inline void pl_byteorder_put_u24le(uint8_t *p, uint32_t v)
{
    assert(p != NULL);
    assert(v <= 0xFFFFFFu);
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
}

/** Writes v to p[0..2], big-endian. v must fit in 24 bits. */
static inline void pl_byteorder_put_u24be(uint8_t *p, uint32_t v)
{
    assert(p != NULL);
    assert(v <= 0xFFFFFFu);
    p[0] = (uint8_t)(v >> 16);
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)v;
}

/* -------------------------------------------------------------------------------------------
 * Unsigned, 32 bits
 * ------------------------------------------------------------------------------------------- */

/** Reads p[0..3] as a little-endian 32-bit value. */
static inline uint32_t pl_byteorder_get_u32le(const uint8_t *p)
{
    assert(p != NULL);
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/** Reads p[0..3] as a big-endian 32-bit value. */
static inline uint32_t pl_byteorder_get_u32be(const uint8_t *p)
{
    assert(p != NULL);
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

/** Writes v to p[0..3], little-endian. */
static inline void pl_byteorder_put_u32le(uint8_t *p, uint32_t v)
{
    assert(p != NULL);
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

/** Writes v to p[0..3], big-endian. */
static inline void pl_byteorder_put_u32be(uint8_t *p, uint32_t v)
{
    assert(p != NULL);
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

/* -------------------------------------------------------------------------------------------
 * Unsigned, 64 bits
 * ------------------------------------------------------------------------------------------- */

/** Reads p[0..7] as a little-endian 64-bit value. */
static inline uint64_t pl_byteorder_get_u64le(const uint8_t *p)
{
    assert(p != NULL);
    return (uint64_t)p[0] | ((uint64_t)p[1] << 8) | ((uint64_t)p[2] << 16) |
           ((uint64_t)p[3] << 24) | ((uint64_t)p[4] << 32) | ((uint64_t)p[5] << 40) |
           ((uint64_t)p[6] << 48) | ((uint64_t)p[7] << 56);
}

/** Reads p[0..7] as a big-endian 64-bit value. */
static inline uint64_t pl_byteorder_get_u64be(const uint8_t *p)
{
    assert(p != NULL);
    return ((uint64_t)p[0] << 56) | ((uint64_t)p[1] << 48) | ((uint64_t)p[2] << 40) |
           ((uint64_t)p[3] << 32) | ((uint64_t)p[4] << 24) | ((uint64_t)p[5] << 16) |
           ((uint64_t)p[6] << 8) | (uint64_t)p[7];
}

/** Writes v to p[0..7], little-endian. */
static inline void pl_byteorder_put_u64le(uint8_t *p, uint64_t v)
{
    assert(p != NULL);
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
    p[4] = (uint8_t)(v >> 32);
    p[5] = (uint8_t)(v >> 40);
    p[6] = (uint8_t)(v >> 48);
    p[7] = (uint8_t)(v >> 56);
}

/** Writes v to p[0..7], big-endian. */
static inline void pl_byteorder_put_u64be(uint8_t *p, uint64_t v)
{
    assert(p != NULL);
    p[0] = (uint8_t)(v >> 56);
    p[1] = (uint8_t)(v >> 48);
    p[2] = (uint8_t)(v >> 40);
    p[3] = (uint8_t)(v >> 32);
    p[4] = (uint8_t)(v >> 24);
    p[5] = (uint8_t)(v >> 16);
    p[6] = (uint8_t)(v >> 8);
    p[7] = (uint8_t)v;
}

/* -------------------------------------------------------------------------------------------
 * Signed
 *
 * A get reads the unsigned value and copies its bits into the signed type. intN_t is two's
 * complement by definition (C11 7.20.1.1), so the copy is defined for every value, where a
 * cast of an unsigned value above INTN_MAX would be implementation-defined. A put converts to
 * the unsigned type, which C defines as reduction modulo 2^N.
 * ------------------------------------------------------------------------------------------- */

/** Reads p[0..1] as a little-endian 16-bit two's-complement value. */
static inline int16_t pl_byteorder_get_i16le(const uint8_t *p)
{
    const uint16_t u = pl_byteorder_get_u16le(p);
    int16_t        v;
    memcpy(&v, &u, sizeof v);
    return v;
}

/** Reads p[0..1] as a big-endian 16-bit two's-complement value. */
static inline int16_t pl_byteorder_get_i16be(const uint8_t *p)
{
    const uint16_t u = pl_byteorder_get_u16be(p);
    int16_t        v;
    memcpy(&v, &u, sizeof v);
    return v;
}

/** Writes v to p[0..1], little-endian, two's complement. */
static inline void pl_byteorder_put_i16le(uint8_t *p, int16_t v)
{
    pl_byteorder_put_u16le(p, (uint16_t)v);
}

/** Writes v to p[0..1], big-endian, two's complement. */
static inline void pl_byteorder_put_i16be(uint8_t *p, int16_t v)
{
    pl_byteorder_put_u16be(p, (uint16_t)v);
}

/** Sign-extends a 24-bit two's-complement value in the low bits of u. Not part of the API. */
static inline int32_t pl_byteorder_sign_extend_24_(uint32_t u)
{
    if (u & 0x800000u) {
        u |= 0xFF000000u;
    }
    int32_t v;
    memcpy(&v, &u, sizeof v);
    return v;
}

/** Reads p[0..2] as a little-endian 24-bit two's-complement value, sign-extended. */
static inline int32_t pl_byteorder_get_i24le(const uint8_t *p)
{
    return pl_byteorder_sign_extend_24_(pl_byteorder_get_u24le(p));
}

/** Reads p[0..2] as a big-endian 24-bit two's-complement value, sign-extended. */
static inline int32_t pl_byteorder_get_i24be(const uint8_t *p)
{
    return pl_byteorder_sign_extend_24_(pl_byteorder_get_u24be(p));
}

/** Writes v to p[0..2], little-endian, two's complement. v must lie in [-2^23, 2^23 - 1]. */
static inline void pl_byteorder_put_i24le(uint8_t *p, int32_t v)
{
    assert(v >= -8388608L && v <= 8388607L);
    pl_byteorder_put_u24le(p, (uint32_t)v & 0xFFFFFFu);
}

/** Writes v to p[0..2], big-endian, two's complement. v must lie in [-2^23, 2^23 - 1]. */
static inline void pl_byteorder_put_i24be(uint8_t *p, int32_t v)
{
    assert(v >= -8388608L && v <= 8388607L);
    pl_byteorder_put_u24be(p, (uint32_t)v & 0xFFFFFFu);
}

/** Reads p[0..3] as a little-endian 32-bit two's-complement value. */
static inline int32_t pl_byteorder_get_i32le(const uint8_t *p)
{
    const uint32_t u = pl_byteorder_get_u32le(p);
    int32_t        v;
    memcpy(&v, &u, sizeof v);
    return v;
}

/** Reads p[0..3] as a big-endian 32-bit two's-complement value. */
static inline int32_t pl_byteorder_get_i32be(const uint8_t *p)
{
    const uint32_t u = pl_byteorder_get_u32be(p);
    int32_t        v;
    memcpy(&v, &u, sizeof v);
    return v;
}

/** Writes v to p[0..3], little-endian, two's complement. */
static inline void pl_byteorder_put_i32le(uint8_t *p, int32_t v)
{
    pl_byteorder_put_u32le(p, (uint32_t)v);
}

/** Writes v to p[0..3], big-endian, two's complement. */
static inline void pl_byteorder_put_i32be(uint8_t *p, int32_t v)
{
    pl_byteorder_put_u32be(p, (uint32_t)v);
}

/** Reads p[0..7] as a little-endian 64-bit two's-complement value. */
static inline int64_t pl_byteorder_get_i64le(const uint8_t *p)
{
    const uint64_t u = pl_byteorder_get_u64le(p);
    int64_t        v;
    memcpy(&v, &u, sizeof v);
    return v;
}

/** Reads p[0..7] as a big-endian 64-bit two's-complement value. */
static inline int64_t pl_byteorder_get_i64be(const uint8_t *p)
{
    const uint64_t u = pl_byteorder_get_u64be(p);
    int64_t        v;
    memcpy(&v, &u, sizeof v);
    return v;
}

/** Writes v to p[0..7], little-endian, two's complement. */
static inline void pl_byteorder_put_i64le(uint8_t *p, int64_t v)
{
    pl_byteorder_put_u64le(p, (uint64_t)v);
}

/** Writes v to p[0..7], big-endian, two's complement. */
static inline void pl_byteorder_put_i64be(uint8_t *p, int64_t v)
{
    pl_byteorder_put_u64be(p, (uint64_t)v);
}

/* -------------------------------------------------------------------------------------------
 * IEEE 754 floats: the value's bit pattern, moved with memcpy
 * ------------------------------------------------------------------------------------------- */

/** Reads p[0..3] as a little-endian IEEE 754 binary32 value. */
static inline float pl_byteorder_get_f32le(const uint8_t *p)
{
    const uint32_t u = pl_byteorder_get_u32le(p);
    float          v;
    memcpy(&v, &u, sizeof v);
    return v;
}

/** Reads p[0..3] as a big-endian IEEE 754 binary32 value. */
static inline float pl_byteorder_get_f32be(const uint8_t *p)
{
    const uint32_t u = pl_byteorder_get_u32be(p);
    float          v;
    memcpy(&v, &u, sizeof v);
    return v;
}

/** Writes v to p[0..3] as little-endian IEEE 754 binary32. */
static inline void pl_byteorder_put_f32le(uint8_t *p, float v)
{
    uint32_t u;
    memcpy(&u, &v, sizeof u);
    pl_byteorder_put_u32le(p, u);
}

/** Writes v to p[0..3] as big-endian IEEE 754 binary32. */
static inline void pl_byteorder_put_f32be(uint8_t *p, float v)
{
    uint32_t u;
    memcpy(&u, &v, sizeof u);
    pl_byteorder_put_u32be(p, u);
}

#if PL_BYTEORDER_HAS_F64

static_assert(sizeof(double) == 8, "pl_byteorder: binary64 double must be 8 bytes");

/** Reads p[0..7] as a little-endian IEEE 754 binary64 value. */
static inline double pl_byteorder_get_f64le(const uint8_t *p)
{
    const uint64_t u = pl_byteorder_get_u64le(p);
    double         v;
    memcpy(&v, &u, sizeof v);
    return v;
}

/** Reads p[0..7] as a big-endian IEEE 754 binary64 value. */
static inline double pl_byteorder_get_f64be(const uint8_t *p)
{
    const uint64_t u = pl_byteorder_get_u64be(p);
    double         v;
    memcpy(&v, &u, sizeof v);
    return v;
}

/** Writes v to p[0..7] as little-endian IEEE 754 binary64. */
static inline void pl_byteorder_put_f64le(uint8_t *p, double v)
{
    uint64_t u;
    memcpy(&u, &v, sizeof u);
    pl_byteorder_put_u64le(p, u);
}

/** Writes v to p[0..7] as big-endian IEEE 754 binary64. */
static inline void pl_byteorder_put_f64be(uint8_t *p, double v)
{
    uint64_t u;
    memcpy(&u, &v, sizeof u);
    pl_byteorder_put_u64be(p, u);
}

#endif /* PL_BYTEORDER_HAS_F64 */

#ifdef __cplusplus
}
#endif

#endif /* PL_BYTEORDER_H */
