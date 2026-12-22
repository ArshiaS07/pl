# A byte ring buffer for one producer and one consumer, without locks.
pl_add_module(ringbuf HEADERS pl_ringbuf.h SOURCES pl_ringbuf.c)
target_link_libraries(pl_ringbuf PUBLIC pl::atomic)

if(PL_BUILD_TESTS)
    pl_add_test(test_pl_ringbuf LIBRARIES pl::ringbuf)
    pl_add_test(test_pl_ringbuf_model LIBRARIES pl::ringbuf)

    # An interrupt against the main loop, on targets whose test support has the periodic
    # interrupt (embedded-tools).
    if(TARGET tools::test_support)
        pl_add_test(test_pl_ringbuf_irq LIBRARIES pl::ringbuf)
    endif()

    if(PL_CXX)
        pl_add_test(test_pl_ringbuf_cxx CXX LIBRARIES pl::ringbuf)
    endif()

    # Two threads; on the host only. A lost byte makes the consumer wait forever, so the test
    # has a time limit; it takes about 0.1 s under ThreadSanitizer.
    if(NOT CMAKE_CROSSCOMPILING)
        find_package(Threads REQUIRED)
        pl_add_test(test_pl_ringbuf_threads LIBRARIES pl::ringbuf Threads::Threads)
        set_tests_properties(test_pl_ringbuf_threads PROPERTIES TIMEOUT 60)
    endif()
    pl_add_assert_test(test_pl_ringbuf_asserts LIBRARIES pl::ringbuf
        CASES init_null_rb init_null_storage capacity_0 capacity_6 put_null_rb write_null_rb
              write_null_src write_all_null_rb write_all_null_src reserve_null_rb
              reserve_null_dst commit_null_rb commit_past_free commit_past_end get_null_rb
              get_null_byte read_null_rb read_null_dst peek_null_rb peek_null_src
              consume_null_rb consume_past_data consume_past_end count_null_rb space_null_rb
              capacity_null_rb)
endif()
