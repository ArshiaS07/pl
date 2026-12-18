# Values in byte buffers, in a given byte order, at any alignment.
pl_add_module(byteorder HEADERS pl_byteorder.h)

if(PL_BUILD_TESTS)
    pl_add_test(test_pl_byteorder LIBRARIES pl::byteorder)
endif()
