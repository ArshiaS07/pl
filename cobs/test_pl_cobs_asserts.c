/**
 * @file  test_pl_cobs_asserts.c
 * @brief The asserts of pl_cobs. The case named by argv[1] passes an invalid pointer; the test
 *        passes when the assert fires (pl_add_assert_test).
 */
#include "pl_check.h"
#include "pl_cobs.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    const char       *c = argc > 1 ? argv[1] : "";
    uint8_t           buf[4] = {0x02u, 0x11u, 0u, 0u};
    uint8_t           out[4];
    size_t            n = 0u;
    pl_cobs_encoder_t enc;
    pl_cobs_decoder_t dec;

    pl_check_expect_assert();
    pl_cobs_encoder_init(&enc, out, sizeof out);
    pl_cobs_decoder_init(&dec, out, sizeof out);

    if (strcmp(c, "encode_null_dst") == 0) {
        (void)pl_cobs_encode(NULL, sizeof out, buf, 1u);
    } else if (strcmp(c, "encode_null_src") == 0) {
        (void)pl_cobs_encode(out, sizeof out, NULL, 1u);
    } else if (strcmp(c, "decode_null_dst") == 0) {
        (void)pl_cobs_decode(NULL, sizeof out, buf, 2u, &n);
    } else if (strcmp(c, "decode_null_src") == 0) {
        (void)pl_cobs_decode(out, sizeof out, NULL, 1u, &n);
    } else if (strcmp(c, "decode_null_decoded") == 0) {
        (void)pl_cobs_decode(out, sizeof out, buf, 2u, NULL);
    } else if (strcmp(c, "encoder_init_null_enc") == 0) {
        pl_cobs_encoder_init(NULL, out, sizeof out);
    } else if (strcmp(c, "encoder_init_null_buf") == 0) {
        pl_cobs_encoder_init(&enc, NULL, sizeof out);
    } else if (strcmp(c, "encoder_put_null_enc") == 0) {
        pl_cobs_encoder_put(NULL, 1u);
    } else if (strcmp(c, "encoder_write_null_enc") == 0) {
        pl_cobs_encoder_write(NULL, buf, 0u);
    } else if (strcmp(c, "encoder_write_null_src") == 0) {
        pl_cobs_encoder_write(&enc, NULL, 1u);
    } else if (strcmp(c, "encoder_finish_null_enc") == 0) {
        (void)pl_cobs_encoder_finish(NULL);
    } else if (strcmp(c, "decoder_init_null_dec") == 0) {
        pl_cobs_decoder_init(NULL, out, sizeof out);
    } else if (strcmp(c, "decoder_init_null_buf") == 0) {
        pl_cobs_decoder_init(&dec, NULL, sizeof out);
    } else if (strcmp(c, "decoder_put_null_dec") == 0) {
        (void)pl_cobs_decoder_put(NULL, 1u);
    } else if (strcmp(c, "decoder_write_null_dec") == 0) {
        (void)pl_cobs_decoder_write(NULL, buf, 0u, &n);
    } else if (strcmp(c, "decoder_write_null_src") == 0) {
        (void)pl_cobs_decoder_write(&dec, NULL, 1u, &n);
    } else if (strcmp(c, "decoder_write_null_used") == 0) {
        (void)pl_cobs_decoder_write(&dec, buf, 0u, NULL);
    } else if (strcmp(c, "decoder_len_null_dec") == 0) {
        (void)pl_cobs_decoder_len(NULL);
    } else if (strcmp(c, "decoder_resync_null_dec") == 0) {
        pl_cobs_decoder_resync(NULL);
    }
    (void)puts("no assertion fired");
    return 1;
}
