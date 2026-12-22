/**
 * @file  pl_crc.c
 * @brief The bit-by-bit CRC engine.
 *
 * The register is kept in the bit order of the input:
 *
 *   refin   the CRC reflected, in the register's low width bits. Data bits enter at bit 0 and
 *           the polynomial is reflected to match.
 *   !refin  the CRC in normal order, aligned to bit 31. Data bits enter at bit 31 and the
 *           polynomial is shifted up to match. Widths under 8 need no special case: the data
 *           bits below the CRC's bits move up into them one shift at a time.
 *
 * finalize brings the register to the low width bits, reflects it if refin and refout differ,
 * and applies xorout.
 */
#include "pl_crc.h"

#include <assert.h>

const pl_crc_model_t pl_crc_16_modbus = {.width = 16u,
                                         .poly = 0x8005u,
                                         .init = 0xFFFFu,
                                         .refin = true,
                                         .refout = true,
                                         .xorout = 0x0000u};

const pl_crc_model_t pl_crc_16_ibm_3740 = {.width = 16u,
                                           .poly = 0x1021u,
                                           .init = 0xFFFFu,
                                           .refin = false,
                                           .refout = false,
                                           .xorout = 0x0000u};

const pl_crc_model_t pl_crc_32_iso_hdlc = {.width = 32u,
                                           .poly = 0x04C11DB7u,
                                           .init = 0xFFFFFFFFu,
                                           .refin = true,
                                           .refout = true,
                                           .xorout = 0xFFFFFFFFu};

/** The low width bits set; width 1 to 32. */
static uint32_t low_bits(unsigned width)
{
    return width == 32u ? UINT32_MAX : ((uint32_t)1 << width) - 1u;
}

/** The low width bits of x in reverse order; width 1 to 32. */
static uint32_t reflect(uint32_t x, unsigned width)
{
    x = ((x >> 1) & 0x55555555u) | ((x & 0x55555555u) << 1);
    x = ((x >> 2) & 0x33333333u) | ((x & 0x33333333u) << 2);
    x = ((x >> 4) & 0x0F0F0F0Fu) | ((x & 0x0F0F0F0Fu) << 4);
    x = ((x >> 8) & 0x00FF00FFu) | ((x & 0x00FF00FFu) << 8);
    x = (x >> 16) | (x << 16);
    return x >> (32u - width);
}

/** Asserts that m is a valid model (pl_crc.h). Compiles to nothing when asserts are off. */
static void assert_valid(const pl_crc_model_t *m)
{
    (void)m;
    assert(m != NULL);
    assert(m->width >= 1u && m->width <= 32u);
    assert((m->poly & ~low_bits(m->width)) == 0u);
    assert((m->init & ~low_bits(m->width)) == 0u);
    assert((m->xorout & ~low_bits(m->width)) == 0u);
}

uint32_t pl_crc_init(const pl_crc_model_t *m)
{
    assert_valid(m);
    if (m->refin) {
        return reflect(m->init, m->width);
    }
    return m->init << (32u - m->width);
}

uint32_t pl_crc_update(const pl_crc_model_t *m, uint32_t reg, const void *data, size_t len)
{
    assert_valid(m);
    assert(data != NULL || len == 0u);

    const uint8_t *p = (const uint8_t *)data;

    if (m->refin) {
        const uint32_t poly = reflect(m->poly, m->width);
        for (size_t i = 0; i < len; ++i) {
            reg ^= (uint32_t)p[i];
            for (unsigned bit = 0; bit < 8u; ++bit) {
                reg = (reg & 1u) ? (reg >> 1) ^ poly : reg >> 1;
            }
        }
    } else {
        const uint32_t poly = m->poly << (32u - m->width);
        for (size_t i = 0; i < len; ++i) {
            reg ^= (uint32_t)p[i] << 24;
            for (unsigned bit = 0; bit < 8u; ++bit) {
                reg = (reg & 0x80000000u) ? (reg << 1) ^ poly : reg << 1;
            }
        }
    }
    return reg;
}

uint32_t pl_crc_finalize(const pl_crc_model_t *m, uint32_t reg)
{
    assert_valid(m);

    uint32_t crc = m->refin ? reg : reg >> (32u - m->width);
    if (m->refin != m->refout) {
        crc = reflect(crc, m->width);
    }
    return (crc ^ m->xorout) & low_bits(m->width);
}

uint32_t pl_crc_compute(const pl_crc_model_t *m, const void *data, size_t len)
{
    return pl_crc_finalize(m, pl_crc_update(m, pl_crc_init(m), data, len));
}
