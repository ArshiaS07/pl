# Values in byte buffers, in a given byte order, at any alignment.
pl_add_module(byteorder HEADERS pl_byteorder.h)

if(PL_BUILD_TESTS)
    pl_add_test(test_pl_byteorder LIBRARIES pl::byteorder)

    # One run per case; each passes when the put's range assert fires.
    add_executable(test_pl_byteorder_asserts test_pl_byteorder_asserts.c)
    target_link_libraries(test_pl_byteorder_asserts PRIVATE pl::byteorder pl_warnings)
    foreach(case IN ITEMS u24le_above u24be_above i24le_above i24le_below i24be_above i24be_below)
        add_test(NAME test_pl_byteorder_assert_${case}
                 COMMAND test_pl_byteorder_asserts ${case})
        set_tests_properties(test_pl_byteorder_assert_${case} PROPERTIES
                             PASS_REGULAR_EXPRESSION "Assertion .* failed")
    endforeach()
endif()
