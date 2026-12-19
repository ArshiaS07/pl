/**
 * @file  test_pl_crc_catalogue.h
 * @brief Every CRC of width 32 or less in the CRC RevEng catalogue (G. Cook, "Catalogue of
 *        parametrised CRC algorithms", last updated 11 December 2024,
 *        https://reveng.sourceforge.io/crc-catalogue/all.htm): its parameters, its check value
 *        (the CRC of the ASCII string "123456789") and its residue.
 *
 * One row per catalogue entry, generated from the entry's parameter line, fields in the
 * catalogue's order: name, then width, poly, init, refin, refout, xorout, then check, residue.
 */
#ifndef TEST_PL_CRC_CATALOGUE_H
#define TEST_PL_CRC_CATALOGUE_H

#include "pl_crc.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    const char    *name;
    pl_crc_model_t model;
    uint32_t       check;
    uint32_t       residue;
} catalogue_entry_t;

/* clang-format off */
static const catalogue_entry_t catalogue[] = {
    {"CRC-3/GSM",                {3,  0x3u,        0x0u,        false, false, 0x7u},        0x4u,        0x2u},
    {"CRC-3/ROHC",               {3,  0x3u,        0x7u,        true,  true,  0x0u},        0x6u,        0x0u},
    {"CRC-4/G-704",              {4,  0x3u,        0x0u,        true,  true,  0x0u},        0x7u,        0x0u},
    {"CRC-4/INTERLAKEN",         {4,  0x3u,        0xFu,        false, false, 0xFu},        0xBu,        0x2u},
    {"CRC-5/EPC-C1G2",           {5,  0x09u,       0x09u,       false, false, 0x00u},       0x00u,       0x00u},
    {"CRC-5/G-704",              {5,  0x15u,       0x00u,       true,  true,  0x00u},       0x07u,       0x00u},
    {"CRC-5/USB",                {5,  0x05u,       0x1Fu,       true,  true,  0x1Fu},       0x19u,       0x06u},
    {"CRC-6/CDMA2000-A",         {6,  0x27u,       0x3Fu,       false, false, 0x00u},       0x0Du,       0x00u},
    {"CRC-6/CDMA2000-B",         {6,  0x07u,       0x3Fu,       false, false, 0x00u},       0x3Bu,       0x00u},
    {"CRC-6/DARC",               {6,  0x19u,       0x00u,       true,  true,  0x00u},       0x26u,       0x00u},
    {"CRC-6/G-704",              {6,  0x03u,       0x00u,       true,  true,  0x00u},       0x06u,       0x00u},
    {"CRC-6/GSM",                {6,  0x2Fu,       0x00u,       false, false, 0x3Fu},       0x13u,       0x3Au},
    {"CRC-7/MMC",                {7,  0x09u,       0x00u,       false, false, 0x00u},       0x75u,       0x00u},
    {"CRC-7/ROHC",               {7,  0x4Fu,       0x7Fu,       true,  true,  0x00u},       0x53u,       0x00u},
    {"CRC-7/UMTS",               {7,  0x45u,       0x00u,       false, false, 0x00u},       0x61u,       0x00u},
    {"CRC-8/AUTOSAR",            {8,  0x2Fu,       0xFFu,       false, false, 0xFFu},       0xDFu,       0x42u},
    {"CRC-8/BLUETOOTH",          {8,  0xA7u,       0x00u,       true,  true,  0x00u},       0x26u,       0x00u},
    {"CRC-8/CDMA2000",           {8,  0x9Bu,       0xFFu,       false, false, 0x00u},       0xDAu,       0x00u},
    {"CRC-8/DARC",               {8,  0x39u,       0x00u,       true,  true,  0x00u},       0x15u,       0x00u},
    {"CRC-8/DVB-S2",             {8,  0xD5u,       0x00u,       false, false, 0x00u},       0xBCu,       0x00u},
    {"CRC-8/GSM-A",              {8,  0x1Du,       0x00u,       false, false, 0x00u},       0x37u,       0x00u},
    {"CRC-8/GSM-B",              {8,  0x49u,       0x00u,       false, false, 0xFFu},       0x94u,       0x53u},
    {"CRC-8/HITAG",              {8,  0x1Du,       0xFFu,       false, false, 0x00u},       0xB4u,       0x00u},
    {"CRC-8/I-432-1",            {8,  0x07u,       0x00u,       false, false, 0x55u},       0xA1u,       0xACu},
    {"CRC-8/I-CODE",             {8,  0x1Du,       0xFDu,       false, false, 0x00u},       0x7Eu,       0x00u},
    {"CRC-8/LTE",                {8,  0x9Bu,       0x00u,       false, false, 0x00u},       0xEAu,       0x00u},
    {"CRC-8/MAXIM-DOW",          {8,  0x31u,       0x00u,       true,  true,  0x00u},       0xA1u,       0x00u},
    {"CRC-8/MIFARE-MAD",         {8,  0x1Du,       0xC7u,       false, false, 0x00u},       0x99u,       0x00u},
    {"CRC-8/NRSC-5",             {8,  0x31u,       0xFFu,       false, false, 0x00u},       0xF7u,       0x00u},
    {"CRC-8/OPENSAFETY",         {8,  0x2Fu,       0x00u,       false, false, 0x00u},       0x3Eu,       0x00u},
    {"CRC-8/ROHC",               {8,  0x07u,       0xFFu,       true,  true,  0x00u},       0xD0u,       0x00u},
    {"CRC-8/SAE-J1850",          {8,  0x1Du,       0xFFu,       false, false, 0xFFu},       0x4Bu,       0xC4u},
    {"CRC-8/SMBUS",              {8,  0x07u,       0x00u,       false, false, 0x00u},       0xF4u,       0x00u},
    {"CRC-8/TECH-3250",          {8,  0x1Du,       0xFFu,       true,  true,  0x00u},       0x97u,       0x00u},
    {"CRC-8/WCDMA",              {8,  0x9Bu,       0x00u,       true,  true,  0x00u},       0x25u,       0x00u},
    {"CRC-10/ATM",               {10, 0x233u,      0x000u,      false, false, 0x000u},      0x199u,      0x000u},
    {"CRC-10/CDMA2000",          {10, 0x3D9u,      0x3FFu,      false, false, 0x000u},      0x233u,      0x000u},
    {"CRC-10/GSM",               {10, 0x175u,      0x000u,      false, false, 0x3FFu},      0x12Au,      0x0C6u},
    {"CRC-11/FLEXRAY",           {11, 0x385u,      0x01Au,      false, false, 0x000u},      0x5A3u,      0x000u},
    {"CRC-11/UMTS",              {11, 0x307u,      0x000u,      false, false, 0x000u},      0x061u,      0x000u},
    {"CRC-12/CDMA2000",          {12, 0xF13u,      0xFFFu,      false, false, 0x000u},      0xD4Du,      0x000u},
    {"CRC-12/DECT",              {12, 0x80Fu,      0x000u,      false, false, 0x000u},      0xF5Bu,      0x000u},
    {"CRC-12/GSM",               {12, 0xD31u,      0x000u,      false, false, 0xFFFu},      0xB34u,      0x178u},
    {"CRC-12/UMTS",              {12, 0x80Fu,      0x000u,      false, true,  0x000u},      0xDAFu,      0x000u},
    {"CRC-13/BBC",               {13, 0x1CF5u,     0x0000u,     false, false, 0x0000u},     0x04FAu,     0x0000u},
    {"CRC-14/DARC",              {14, 0x0805u,     0x0000u,     true,  true,  0x0000u},     0x082Du,     0x0000u},
    {"CRC-14/GSM",               {14, 0x202Du,     0x0000u,     false, false, 0x3FFFu},     0x30AEu,     0x031Eu},
    {"CRC-15/CAN",               {15, 0x4599u,     0x0000u,     false, false, 0x0000u},     0x059Eu,     0x0000u},
    {"CRC-15/MPT1327",           {15, 0x6815u,     0x0000u,     false, false, 0x0001u},     0x2566u,     0x6815u},
    {"CRC-16/ARC",               {16, 0x8005u,     0x0000u,     true,  true,  0x0000u},     0xBB3Du,     0x0000u},
    {"CRC-16/CDMA2000",          {16, 0xC867u,     0xFFFFu,     false, false, 0x0000u},     0x4C06u,     0x0000u},
    {"CRC-16/CMS",               {16, 0x8005u,     0xFFFFu,     false, false, 0x0000u},     0xAEE7u,     0x0000u},
    {"CRC-16/DDS-110",           {16, 0x8005u,     0x800Du,     false, false, 0x0000u},     0x9ECFu,     0x0000u},
    {"CRC-16/DECT-R",            {16, 0x0589u,     0x0000u,     false, false, 0x0001u},     0x007Eu,     0x0589u},
    {"CRC-16/DECT-X",            {16, 0x0589u,     0x0000u,     false, false, 0x0000u},     0x007Fu,     0x0000u},
    {"CRC-16/DNP",               {16, 0x3D65u,     0x0000u,     true,  true,  0xFFFFu},     0xEA82u,     0x66C5u},
    {"CRC-16/EN-13757",          {16, 0x3D65u,     0x0000u,     false, false, 0xFFFFu},     0xC2B7u,     0xA366u},
    {"CRC-16/GENIBUS",           {16, 0x1021u,     0xFFFFu,     false, false, 0xFFFFu},     0xD64Eu,     0x1D0Fu},
    {"CRC-16/GSM",               {16, 0x1021u,     0x0000u,     false, false, 0xFFFFu},     0xCE3Cu,     0x1D0Fu},
    {"CRC-16/IBM-3740",          {16, 0x1021u,     0xFFFFu,     false, false, 0x0000u},     0x29B1u,     0x0000u},
    {"CRC-16/IBM-SDLC",          {16, 0x1021u,     0xFFFFu,     true,  true,  0xFFFFu},     0x906Eu,     0xF0B8u},
    {"CRC-16/ISO-IEC-14443-3-A", {16, 0x1021u,     0xC6C6u,     true,  true,  0x0000u},     0xBF05u,     0x0000u},
    {"CRC-16/KERMIT",            {16, 0x1021u,     0x0000u,     true,  true,  0x0000u},     0x2189u,     0x0000u},
    {"CRC-16/LJ1200",            {16, 0x6F63u,     0x0000u,     false, false, 0x0000u},     0xBDF4u,     0x0000u},
    {"CRC-16/M17",               {16, 0x5935u,     0xFFFFu,     false, false, 0x0000u},     0x772Bu,     0x0000u},
    {"CRC-16/MAXIM-DOW",         {16, 0x8005u,     0x0000u,     true,  true,  0xFFFFu},     0x44C2u,     0xB001u},
    {"CRC-16/MCRF4XX",           {16, 0x1021u,     0xFFFFu,     true,  true,  0x0000u},     0x6F91u,     0x0000u},
    {"CRC-16/MODBUS",            {16, 0x8005u,     0xFFFFu,     true,  true,  0x0000u},     0x4B37u,     0x0000u},
    {"CRC-16/NRSC-5",            {16, 0x080Bu,     0xFFFFu,     true,  true,  0x0000u},     0xA066u,     0x0000u},
    {"CRC-16/OPENSAFETY-A",      {16, 0x5935u,     0x0000u,     false, false, 0x0000u},     0x5D38u,     0x0000u},
    {"CRC-16/OPENSAFETY-B",      {16, 0x755Bu,     0x0000u,     false, false, 0x0000u},     0x20FEu,     0x0000u},
    {"CRC-16/PROFIBUS",          {16, 0x1DCFu,     0xFFFFu,     false, false, 0xFFFFu},     0xA819u,     0xE394u},
    {"CRC-16/RIELLO",            {16, 0x1021u,     0xB2AAu,     true,  true,  0x0000u},     0x63D0u,     0x0000u},
    {"CRC-16/SPI-FUJITSU",       {16, 0x1021u,     0x1D0Fu,     false, false, 0x0000u},     0xE5CCu,     0x0000u},
    {"CRC-16/T10-DIF",           {16, 0x8BB7u,     0x0000u,     false, false, 0x0000u},     0xD0DBu,     0x0000u},
    {"CRC-16/TELEDISK",          {16, 0xA097u,     0x0000u,     false, false, 0x0000u},     0x0FB3u,     0x0000u},
    {"CRC-16/TMS37157",          {16, 0x1021u,     0x89ECu,     true,  true,  0x0000u},     0x26B1u,     0x0000u},
    {"CRC-16/UMTS",              {16, 0x8005u,     0x0000u,     false, false, 0x0000u},     0xFEE8u,     0x0000u},
    {"CRC-16/USB",               {16, 0x8005u,     0xFFFFu,     true,  true,  0xFFFFu},     0xB4C8u,     0xB001u},
    {"CRC-16/XMODEM",            {16, 0x1021u,     0x0000u,     false, false, 0x0000u},     0x31C3u,     0x0000u},
    {"CRC-17/CAN-FD",            {17, 0x1685Bu,    0x00000u,    false, false, 0x00000u},    0x04F03u,    0x00000u},
    {"CRC-21/CAN-FD",            {21, 0x102899u,   0x000000u,   false, false, 0x000000u},   0x0ED841u,   0x000000u},
    {"CRC-24/BLE",               {24, 0x00065Bu,   0x555555u,   true,  true,  0x000000u},   0xC25A56u,   0x000000u},
    {"CRC-24/FLEXRAY-A",         {24, 0x5D6DCBu,   0xFEDCBAu,   false, false, 0x000000u},   0x7979BDu,   0x000000u},
    {"CRC-24/FLEXRAY-B",         {24, 0x5D6DCBu,   0xABCDEFu,   false, false, 0x000000u},   0x1F23B8u,   0x000000u},
    {"CRC-24/INTERLAKEN",        {24, 0x328B63u,   0xFFFFFFu,   false, false, 0xFFFFFFu},   0xB4F3E6u,   0x144E63u},
    {"CRC-24/LTE-A",             {24, 0x864CFBu,   0x000000u,   false, false, 0x000000u},   0xCDE703u,   0x000000u},
    {"CRC-24/LTE-B",             {24, 0x800063u,   0x000000u,   false, false, 0x000000u},   0x23EF52u,   0x000000u},
    {"CRC-24/OPENPGP",           {24, 0x864CFBu,   0xB704CEu,   false, false, 0x000000u},   0x21CF02u,   0x000000u},
    {"CRC-24/OS-9",              {24, 0x800063u,   0xFFFFFFu,   false, false, 0xFFFFFFu},   0x200FA5u,   0x800FE3u},
    {"CRC-30/CDMA",              {30, 0x2030B9C7u, 0x3FFFFFFFu, false, false, 0x3FFFFFFFu}, 0x04C34ABFu, 0x34EFA55Au},
    {"CRC-31/PHILIPS",           {31, 0x04C11DB7u, 0x7FFFFFFFu, false, false, 0x7FFFFFFFu}, 0x0CE9E46Cu, 0x4EAF26F1u},
    {"CRC-32/AIXM",              {32, 0x814141ABu, 0x00000000u, false, false, 0x00000000u}, 0x3010BF7Fu, 0x00000000u},
    {"CRC-32/AUTOSAR",           {32, 0xF4ACFB13u, 0xFFFFFFFFu, true,  true,  0xFFFFFFFFu}, 0x1697D06Au, 0x904CDDBFu},
    {"CRC-32/BASE91-D",          {32, 0xA833982Bu, 0xFFFFFFFFu, true,  true,  0xFFFFFFFFu}, 0x87315576u, 0x45270551u},
    {"CRC-32/BZIP2",             {32, 0x04C11DB7u, 0xFFFFFFFFu, false, false, 0xFFFFFFFFu}, 0xFC891918u, 0xC704DD7Bu},
    {"CRC-32/CD-ROM-EDC",        {32, 0x8001801Bu, 0x00000000u, true,  true,  0x00000000u}, 0x6EC2EDC4u, 0x00000000u},
    {"CRC-32/CKSUM",             {32, 0x04C11DB7u, 0x00000000u, false, false, 0xFFFFFFFFu}, 0x765E7680u, 0xC704DD7Bu},
    {"CRC-32/ISCSI",             {32, 0x1EDC6F41u, 0xFFFFFFFFu, true,  true,  0xFFFFFFFFu}, 0xE3069283u, 0xB798B438u},
    {"CRC-32/ISO-HDLC",          {32, 0x04C11DB7u, 0xFFFFFFFFu, true,  true,  0xFFFFFFFFu}, 0xCBF43926u, 0xDEBB20E3u},
    {"CRC-32/JAMCRC",            {32, 0x04C11DB7u, 0xFFFFFFFFu, true,  true,  0x00000000u}, 0x340BC6D9u, 0x00000000u},
    {"CRC-32/MEF",               {32, 0x741B8CD7u, 0xFFFFFFFFu, true,  true,  0x00000000u}, 0xD2C22F51u, 0x00000000u},
    {"CRC-32/MPEG-2",            {32, 0x04C11DB7u, 0xFFFFFFFFu, false, false, 0x00000000u}, 0x0376E6E7u, 0x00000000u},
    {"CRC-32/XFER",              {32, 0x000000AFu, 0x00000000u, false, false, 0x00000000u}, 0xBD0BE338u, 0x00000000u},
};
/* clang-format on */

#endif /* TEST_PL_CRC_CATALOGUE_H */
