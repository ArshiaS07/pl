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
 * Names are pl_byteorder_<get|put>_<type><width><le|be>: type u is unsigned, width 16, 24, 32
 * or 64 bits. A 24-bit value travels in a uint32_t.
 *
 * Bytes are assembled with shifts, so the buffer needs no alignment. Each byte is widened to
 * the value's unsigned type before it is shifted: a uint8_t would otherwise be promoted to
 * int, and on AVR, where int is 16 bits, 0xFF << 8 already overflows it. On targets with
 * unaligned access the compiler turns the shifts into one load or store.
 *
 * p must not be NULL.
 */
#ifndef PL_BYTEORDER_H
#define PL_BYTEORDER_H

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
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

#ifdef __cplusplus
}
#endif

#endif /* PL_BYTEORDER_H */
