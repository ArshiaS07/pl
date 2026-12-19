/**
 * @file  pl_ringbuf.c
 * @brief The ring's index arithmetic and memory ordering.
 *
 * Each side loads its own index relaxed, since no other context stores it, and the other side's
 * index with acquire order. It stores its own index with release order, after touching the
 * bytes.
 */
#include "pl_ringbuf.h"

#include <assert.h>
#include <stdatomic.h>

void pl_ringbuf_init(pl_ringbuf_t *rb, uint8_t *storage, size_t capacity)
{
    assert(rb != NULL);
    assert(storage != NULL);
    assert(capacity != 0u && (capacity & (capacity - 1u)) == 0u); /* one bit set */

    rb->buf = storage;
    rb->mask = capacity - 1u;
    atomic_init(&rb->head, 0u);
    atomic_init(&rb->tail, 0u);
}

bool pl_ringbuf_put(pl_ringbuf_t *rb, uint8_t byte)
{
    assert(rb != NULL);

    const size_t head = atomic_load_explicit(&rb->head, memory_order_relaxed);
    const size_t tail = atomic_load_explicit(&rb->tail, memory_order_acquire);

    if (head - tail == rb->mask + 1u) {
        return false;
    }
    rb->buf[head & rb->mask] = byte;
    atomic_store_explicit(&rb->head, head + 1u, memory_order_release);
    return true;
}

bool pl_ringbuf_get(pl_ringbuf_t *rb, uint8_t *byte)
{
    assert(rb != NULL);
    assert(byte != NULL);

    const size_t tail = atomic_load_explicit(&rb->tail, memory_order_relaxed);
    const size_t head = atomic_load_explicit(&rb->head, memory_order_acquire);

    if (head == tail) {
        return false;
    }
    *byte = rb->buf[tail & rb->mask];
    atomic_store_explicit(&rb->tail, tail + 1u, memory_order_release);
    return true;
}

size_t pl_ringbuf_count(const pl_ringbuf_t *rb)
{
    assert(rb != NULL);

    /* tail first: head only grows, so a head loaded later is never behind it. */
    const size_t tail = atomic_load_explicit(&rb->tail, memory_order_acquire);
    const size_t head = atomic_load_explicit(&rb->head, memory_order_acquire);

    return head - tail;
}

size_t pl_ringbuf_space(const pl_ringbuf_t *rb)
{
    return pl_ringbuf_capacity(rb) - pl_ringbuf_count(rb);
}

size_t pl_ringbuf_capacity(const pl_ringbuf_t *rb)
{
    assert(rb != NULL);

    return rb->mask + 1u;
}
