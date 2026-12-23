/**
 * @file  pl_crc.h
 * @brief Cyclic redundancy checks of any width from 1 to 32 bits, described by the standard
 *        parameter model.
 *
 * A CRC is described by six parameters (R. Williams, "A Painless Guide to CRC Error Detection
 * Algorithms", 1993), in the form the CRC RevEng catalogue lists them:
 *
 *   width   bits of the CRC, 1 to 32
 *   poly    generator polynomial in normal form, without its top bit
 *   init    register value before the first byte
 *   refin   bytes enter least significant bit first
 *   refout  register reflected before the final XOR
 *   xorout  value XORed into the register at the end
 *
 * CRC-16/MODBUS is {16, 0x8005, 0xFFFF, true, true, 0x0000}: the fields of pl_crc_model_t are
 * in the catalogue's order, so a catalogue line translates field by field.
 *
 * For a whole buffer, pl_crc_compute(). For data that arrives in pieces, pl_crc_init(), then
 * pl_crc_update() for each piece, then pl_crc_finish(). The value passed between those three
 * is the engine's register, not a CRC: pass it on without interpreting it.
 *
 * The engine works bit by bit, with no table, and keeps no state of its own. Every function
 * asserts that the model is valid: model not NULL, width 1 to 32, and poly, init and xorout within
 * width bits.
 */
#ifndef PL_CRC_H
#define PL_CRC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** A CRC, in the parameters of the CRC RevEng catalogue. */
typedef struct {
    uint8_t  width;  /**< bits of the CRC, 1 to 32 */
    uint32_t poly;   /**< generator polynomial, normal form, without the top bit */
    uint32_t init;   /**< register before the first byte */
    bool     refin;  /**< bytes enter least significant bit first */
    bool     refout; /**< register reflected before the final XOR */
    uint32_t xorout; /**< XORed into the register at the end */
} pl_crc_model_t;

/**
 * CRC-16/MODBUS: width 16, poly 0x8005, init 0xFFFF, refin, refout, xorout 0x0000; check value
 * 0x4B37. Modbus RTU sends it low byte first.
 */
extern const pl_crc_model_t pl_crc_16_modbus;

/**
 * CRC-16/IBM-3740, also listed as CRC-16/CCITT-FALSE and CRC-16/AUTOSAR: width 16, poly
 * 0x1021, init 0xFFFF, no reflection, xorout 0x0000; check value 0x29B1.
 */
extern const pl_crc_model_t pl_crc_16_ibm_3740;

/**
 * CRC-32/ISO-HDLC, the CRC-32 of Ethernet, PPP and zlib: width 32, poly 0x04C11DB7, init
 * 0xFFFFFFFF, refin, refout, xorout 0xFFFFFFFF; check value 0xCBF43926.
 */
extern const pl_crc_model_t pl_crc_32_iso_hdlc;

/** The register before any data. */
uint32_t pl_crc_init(const pl_crc_model_t *model);

/** The register after len more bytes at data. data may be NULL when len is 0. */
uint32_t pl_crc_update(const pl_crc_model_t *model, uint32_t reg, const void *data, size_t len);

/** The CRC of the data that went into reg, in the low width bits. */
uint32_t pl_crc_finish(const pl_crc_model_t *model, uint32_t reg);

/** The CRC of len bytes at data: init, update and finish in one call. */
uint32_t pl_crc_compute(const pl_crc_model_t *model, const void *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* PL_CRC_H */
