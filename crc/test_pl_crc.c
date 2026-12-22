/**
 * @file  test_pl_crc.c
 * @brief pl_crc against the CRC RevEng catalogue: every entry's check value, computed whole,
 *        in two pieces at every split point and one byte at a time; and the CRC of no data.
 */
#include "pl_check.h"
#include "pl_crc.h"
#include "test_pl_crc_catalogue.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* The catalogue's check message, without its terminating NUL. */
static const char check_message[] = "123456789";
#define CHECK_LEN (sizeof check_message - 1u)

#define CATALOGUE_LEN (sizeof catalogue / sizeof catalogue[0])

/* Checks one computed CRC against an entry's check value, naming the entry on a mismatch. */
static void check_crc(const catalogue_entry_t *e, uint32_t crc, const char *how)
{
    if (crc != e->check) {
        (void)fprintf(stderr, "%s, %s:\n", e->name, how);
    }
    PL_CHECK_EQ(crc, e->check);
}

static const catalogue_entry_t *find(const char *name)
{
    for (size_t i = 0; i < CATALOGUE_LEN; ++i) {
        if (strcmp(catalogue[i].name, name) == 0) {
            return &catalogue[i];
        }
    }
    (void)fprintf(stderr, "%s: not in the catalogue table\n", name);
    return NULL;
}

static void test_whole(void)
{
    for (size_t i = 0; i < CATALOGUE_LEN; ++i) {
        const catalogue_entry_t *e = &catalogue[i];
        check_crc(e, pl_crc_compute(&e->model, check_message, CHECK_LEN), "whole");
    }
}

static void test_split(void)
{
    for (size_t i = 0; i < CATALOGUE_LEN; ++i) {
        const catalogue_entry_t *e = &catalogue[i];
        for (size_t k = 0; k <= CHECK_LEN; ++k) {
            uint32_t reg = pl_crc_init(&e->model);
            reg = pl_crc_update(&e->model, reg, check_message, k);
            reg = pl_crc_update(&e->model, reg, check_message + k, CHECK_LEN - k);
            check_crc(e, pl_crc_finalize(&e->model, reg), "in two pieces");
        }
    }
}

static void test_bytewise(void)
{
    for (size_t i = 0; i < CATALOGUE_LEN; ++i) {
        const catalogue_entry_t *e = &catalogue[i];
        uint32_t                 reg = pl_crc_init(&e->model);
        for (size_t k = 0; k < CHECK_LEN; ++k) {
            reg = pl_crc_update(&e->model, reg, &check_message[k], 1u);
        }
        check_crc(e, pl_crc_finalize(&e->model, reg), "one byte at a time");
    }
}

/* With no data the CRC is init, reflected if refin and refout differ, XORed with xorout. */
static void test_empty(void)
{
    static const struct {
        const char *name;
        uint32_t    crc;
    } cases[] = {
        {"CRC-32/ISO-HDLC", 0x00000000u}, /* init 0xFFFFFFFF, xorout 0xFFFFFFFF */
        {"CRC-16/MODBUS", 0xFFFFu},       /* init 0xFFFF, no xorout */
        {"CRC-3/GSM", 0x7u},              /* init 0, xorout 0x7 */
        {"CRC-12/UMTS", 0x000u},          /* refin != refout, init 0 */
        {"CRC-5/USB", 0x00u},             /* init 0x1F, xorout 0x1F */
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        const catalogue_entry_t *e = find(cases[i].name);
        PL_CHECK(e != NULL);
        if (e != NULL) {
            PL_CHECK_EQ(pl_crc_compute(&e->model, NULL, 0u), cases[i].crc);
        }
    }
}

/*
 * A message followed by its own CRC leaves the catalogue's residue: finalize, then xorout undone.
 * The CRC goes after the message in the order its bits are sent: low byte first for a reflected
 * CRC (Modbus RTU sends CRC-16/MODBUS this way), high byte first otherwise. Only whole-byte CRCs
 * with refin equal to refout can be appended so.
 */
static void test_residue(void)
{
    size_t tested = 0;

    for (size_t i = 0; i < CATALOGUE_LEN; ++i) {
        const catalogue_entry_t *e = &catalogue[i];
        if (e->model.width % 8u != 0u || e->model.refin != e->model.refout) {
            continue;
        }
        uint8_t      codeword[CHECK_LEN + 4u];
        const size_t n = e->model.width / 8u;
        memcpy(codeword, check_message, CHECK_LEN);
        for (size_t k = 0; k < n; ++k) {
            const size_t shift = e->model.refout ? 8u * k : 8u * (n - 1u - k);
            codeword[CHECK_LEN + k] = (uint8_t)(e->check >> shift);
        }
        const uint32_t reg =
            pl_crc_update(&e->model, pl_crc_init(&e->model), codeword, CHECK_LEN + n);
        const uint32_t residue = pl_crc_finalize(&e->model, reg) ^ e->model.xorout;
        if (residue != e->residue) {
            (void)fprintf(stderr, "%s, residue:\n", e->name);
        }
        PL_CHECK_EQ(residue, e->residue);
        ++tested;
    }
    PL_CHECK(tested > 0u);
}

/* The named models match their catalogue entries field by field. */
static void test_named(void)
{
    static const struct {
        const pl_crc_model_t *model;
        const char           *name;
    } cases[] = {
        {&pl_crc_16_modbus, "CRC-16/MODBUS"},
        {&pl_crc_16_ibm_3740, "CRC-16/IBM-3740"},
        {&pl_crc_32_iso_hdlc, "CRC-32/ISO-HDLC"},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        const pl_crc_model_t    *m = cases[i].model;
        const catalogue_entry_t *e = find(cases[i].name);
        PL_CHECK(e != NULL);
        if (e != NULL) {
            PL_CHECK_EQ(m->width, e->model.width);
            PL_CHECK_EQ(m->poly, e->model.poly);
            PL_CHECK_EQ(m->init, e->model.init);
            PL_CHECK_EQ(m->refin, e->model.refin);
            PL_CHECK_EQ(m->refout, e->model.refout);
            PL_CHECK_EQ(m->xorout, e->model.xorout);
            check_crc(e, pl_crc_compute(m, check_message, CHECK_LEN), "named model");
        }
    }
}

int main(void)
{
    test_whole();
    test_split();
    test_bytewise();
    test_empty();
    test_residue();
    test_named();
    return PL_CHECK_RESULT();
}
