# Values in byte buffers, in a given byte order, at any alignment.
pl_add_module(byteorder HEADERS pl_byteorder.h)

if(PL_BUILD_TESTS)
    pl_add_test(test_pl_byteorder LIBRARIES pl::byteorder)
    pl_add_assert_test(test_pl_byteorder_asserts LIBRARIES pl::byteorder
        CASES u24le_above u24be_above i24le_above i24le_below i24be_above i24be_below)
endif()
