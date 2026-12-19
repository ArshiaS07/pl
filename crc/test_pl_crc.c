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

int main(void)
{
    test_whole();
    test_split();
    test_bytewise();
    test_empty();
    return PL_CHECK_RESULT();
}
