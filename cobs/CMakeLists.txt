# Consistent Overhead Byte Stuffing.
pl_add_module(cobs HEADERS pl_cobs.h SOURCES pl_cobs.c)

if(PL_BUILD_TESTS)
    pl_add_test(test_pl_cobs LIBRARIES pl::cobs)
    pl_add_test(test_pl_cobs_model LIBRARIES pl::cobs)
    pl_add_assert_test(test_pl_cobs_asserts LIBRARIES pl::cobs
        CASES encode_null_dst encode_null_src decode_null_dst decode_null_src decode_null_decoded
              encoder_init_null_enc encoder_init_null_buf encoder_put_null_enc
              encoder_write_null_enc encoder_write_null_src encoder_finish_null_enc
              decoder_init_null_dec decoder_init_null_buf decoder_put_null_dec
              decoder_write_null_dec decoder_write_null_src decoder_write_null_used
              decoder_len_null_dec decoder_resync_null_dec)
endif()
