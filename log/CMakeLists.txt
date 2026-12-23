# Log messages of an application, one line of text each.
pl_add_module(log HEADERS pl_log.h SOURCES pl_log.c)

if(PL_BUILD_TESTS)
    pl_add_test(test_pl_log LIBRARIES pl::log)

    if(PL_CXX)
        pl_add_test(test_pl_log_cxx CXX LIBRARIES pl::log)
    endif()

    # Several threads; on the host only.
    if(NOT CMAKE_CROSSCOMPILING)
        find_package(Threads REQUIRED)
        pl_add_test(test_pl_log_threads LIBRARIES pl::log Threads::Threads)
        set_tests_properties(test_pl_log_threads PROPERTIES TIMEOUT 60)
    endif()
    pl_add_assert_test(test_pl_log_asserts LIBRARIES pl::log
        CASES init_null init_no_output init_lock_only init_unlock_only write_level_none
              write_level_5 write_null_module write_null_format stats_null)
endif()
