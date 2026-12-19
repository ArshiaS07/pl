# Cyclic redundancy checks of width 1 to 32, described by the standard model.
pl_add_module(crc HEADERS pl_crc.h SOURCES pl_crc.c)

if(PL_BUILD_TESTS)
    pl_add_test(test_pl_crc LIBRARIES pl::crc)
    pl_add_assert_test(test_pl_crc_asserts LIBRARIES pl::crc
        CASES width_0 width_33 poly_wide init_wide xorout_wide null_model null_data)
endif()
