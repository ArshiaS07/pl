/**
 * @file  pl_rtt.c
 * @brief Output to a debug probe through the memory of the target.
 *
 * Layout of the control block: SEGGER, "RTT", https://kb.segger.com/RTT, and the declarations of
 * SEGGER_RTT_CB and SEGGER_RTT_BUFFER_UP. The target writes only the write position and the probe
 * only the read position and the flags. The ring is empty if both positions are equal and therefore
 * holds at most size - 1 bytes.
 */
#include "pl_rtt.h"

#include <assert.h>
#include <limits.h>
#include <stdatomic.h>
#include <string.h>

typedef struct {
    const char      *name;
    unsigned char   *buffer;
    unsigned         size;
    _Atomic unsigned write; /* position of the next byte, less than size */
    _Atomic unsigned read;  /* written by the probe */
    unsigned         flags; /* requested behaviour if the ring is full; not used */
} channel_t;

typedef struct {
    char      id[16];
    int       up_count;   /* target to probe */
    int       down_count; /* probe to target */
    channel_t up;
} control_t;

/* The probe finds the block by its symbol or searches the RAM for the identification. */
extern control_t control __asm__("_SEGGER_RTT");
control_t        control;

/* The identification in reverse order: a search must not find this copy. */
static const char id_reversed[] = {'T', 'T', 'R', ' ', 'R', 'E', 'G', 'G', 'E', 'S'};

void pl_rtt_init(void *buffer, size_t size)
{
    assert(buffer != NULL);
    assert(size >= 2u && size <= UINT_MAX);

    /* The probe may already read the block of an earlier call. The identification is therefore
     * removed first and written last. */
    memset(control.id, 0, sizeof control.id);
    atomic_thread_fence(memory_order_seq_cst);

    control.up_count = 1;
    control.down_count = 0;
    control.up.name = "Terminal"; /* name of channel 0 in SEGGER's programs */
    control.up.buffer = buffer;
    control.up.size = (unsigned)size;
    control.up.flags = 0u;
    atomic_store_explicit(&control.up.write, 0u, memory_order_relaxed);
    atomic_store_explicit(&control.up.read, 0u, memory_order_relaxed);
    atomic_thread_fence(memory_order_seq_cst);

    for (size_t i = 0; i < sizeof id_reversed; ++i) {
        control.id[i] = id_reversed[sizeof id_reversed - 1u - i];
    }
}

bool pl_rtt_write_all(const void *src, size_t len)
{
    channel_t     *ch = &control.up;
    const unsigned write = atomic_load_explicit(&ch->write, memory_order_relaxed);
    const unsigned read = atomic_load_explicit(&ch->read, memory_order_acquire);

    assert(src != NULL || len == 0u);

    /* Also false before the initialization, when all fields are 0. */
    if (read >= ch->size) {
        return false;
    }

    const size_t space = (read > write ? read - write : ch->size - write + read) - 1u;
    const size_t to_end = ch->size - write;

    if (len > space) {
        return false;
    }
    if (len == 0u) {
        return true;
    }
    if (len < to_end) {
        memcpy(ch->buffer + write, src, len);
        atomic_store_explicit(&ch->write, write + (unsigned)len, memory_order_release);
    } else {
        memcpy(ch->buffer + write, src, to_end);
        memcpy(ch->buffer, (const unsigned char *)src + to_end, len - to_end);
        atomic_store_explicit(&ch->write, (unsigned)(len - to_end), memory_order_release);
    }
    return true;
}
