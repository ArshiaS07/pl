# Output to a debug probe through the memory of the target.
pl_add_module(rtt HEADERS pl_rtt.h SOURCES pl_rtt.c)

if(PL_BUILD_TESTS)
    # The probe is part of this test. On a target with a debug probe, the real one would read the
    # ring at the same time.
    if(NOT CMAKE_SYSTEM_PROCESSOR STREQUAL "arm" OR NOT CMAKE_CROSSCOMPILING)
        pl_add_test(test_pl_rtt LIBRARIES pl::rtt)
    else()
        # The program checks that the probe has read all bytes, CTest that it has printed the first
        # and the last line.
        pl_add_test(test_pl_rtt_probe LIBRARIES pl::rtt)
        set_tests_properties(test_pl_rtt_probe PROPERTIES
                             PASS_REGULAR_EXPRESSION "rtt line 0\n.*rtt line 299\n.*rtt end 300"
                             FAIL_REGULAR_EXPRESSION "failed")
    endif()

    # The probe in a second thread; on the host only.
    if(NOT CMAKE_CROSSCOMPILING)
        find_package(Threads REQUIRED)
        pl_add_test(test_pl_rtt_threads LIBRARIES pl::rtt Threads::Threads)
        set_tests_properties(test_pl_rtt_threads PROPERTIES TIMEOUT 60)
    endif()
    pl_add_assert_test(test_pl_rtt_asserts LIBRARIES pl::rtt
        CASES init_null_buffer init_size_1 init_size_too_large write_all_null_src)
endif()
