/**
 * @file  test_pl_rtt_reader.h
 * @brief The probe in the tests of pl_rtt: reads the ring through the control block, as described
 *        in the documentation of SEGGER RTT.
 */
#ifndef TEST_PL_RTT_READER_H
#define TEST_PL_RTT_READER_H

#include <stdatomic.h>
#include <stddef.h>
#include <string.h>

/* SEGGER_RTT_CB with one element in aUp. Declared here again, independent of pl_rtt.c. */
typedef struct {
    char id[16];
    int  up_count;
    int  down_count;
    struct {
        const char      *name;
        char            *buffer;
        unsigned         size;
        _Atomic unsigned write;
        _Atomic unsigned read;
        unsigned         flags;
    } up;
} reader_control_t;

extern reader_control_t reader_control __asm__("_SEGGER_RTT");

/* Reads up to size bytes. */
static inline size_t reader_read(char *dst, size_t size)
{
    const unsigned write = atomic_load_explicit(&reader_control.up.write, memory_order_acquire);
    unsigned       read = atomic_load_explicit(&reader_control.up.read, memory_order_relaxed);
    size_t         n = 0u;

    while (n < size && read != write) {
        dst[n++] = reader_control.up.buffer[read];
        read = read + 1u < reader_control.up.size ? read + 1u : 0u;
    }
    atomic_store_explicit(&reader_control.up.read, read, memory_order_release);
    return n;
}

#endif /* TEST_PL_RTT_READER_H */
