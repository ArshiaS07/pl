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
#include <string.h>

/** Producer: the free bytes, given the producer's own head. */
static size_t space_from(const pl_ringbuf_t *rb, size_t head)
{
    const size_t tail = atomic_load_explicit(&rb->tail, memory_order_acquire);

    return rb->mask + 1u - (head - tail);
}

/** Consumer: the bytes of data, given the consumer's own tail. */
static size_t count_from(const pl_ringbuf_t *rb, size_t tail)
{
    const size_t head = atomic_load_explicit(&rb->head, memory_order_acquire);

    return head - tail;
}

/** The bytes from index on to the end of the storage. */
static size_t to_end(const pl_ringbuf_t *rb, size_t index)
{
    return rb->mask + 1u - (index & rb->mask);
}

static size_t min_size(size_t a, size_t b)
{
    return a < b ? a : b;
}

/** Producer: the length of the contiguous free region at head. */
static size_t free_run(const pl_ringbuf_t *rb, size_t head)
{
    return min_size(space_from(rb, head), to_end(rb, head));
}

/** Consumer: the length of the contiguous data at tail. */
static size_t data_run(const pl_ringbuf_t *rb, size_t tail)
{
    return min_size(count_from(rb, tail), to_end(rb, tail));
}

/** Producer: copies n bytes, no more than the free space, and publishes them. */
static void copy_in(pl_ringbuf_t *rb, size_t head, const uint8_t *src, size_t n)
{
    if (n == 0u) {
        return;
    }
    const size_t first = min_size(n, to_end(rb, head));

    (void)memcpy(&rb->buf[head & rb->mask], src, first);
    (void)memcpy(rb->buf, src + first, n - first);
    atomic_store_explicit(&rb->head, head + n, memory_order_release);
}

/** Consumer: copies out n bytes, no more than the data, and releases their space. */
static void copy_out(pl_ringbuf_t *rb, size_t tail, uint8_t *dst, size_t n)
{
    if (n == 0u) {
        return;
    }
    const size_t first = min_size(n, to_end(rb, tail));

    (void)memcpy(dst, &rb->buf[tail & rb->mask], first);
    (void)memcpy(dst + first, rb->buf, n - first);
    atomic_store_explicit(&rb->tail, tail + n, memory_order_release);
}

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

    if (space_from(rb, head) == 0u) {
        return false;
    }
    rb->buf[head & rb->mask] = byte;
    atomic_store_explicit(&rb->head, head + 1u, memory_order_release);
    return true;
}

size_t pl_ringbuf_write(pl_ringbuf_t *rb, const void *src, size_t len)
{
    assert(rb != NULL);
    assert(src != NULL || len == 0u);

    const size_t head = atomic_load_explicit(&rb->head, memory_order_relaxed);
    const size_t n = min_size(len, space_from(rb, head));

    copy_in(rb, head, src, n);
    return n;
}

bool pl_ringbuf_write_all(pl_ringbuf_t *rb, const void *src, size_t len)
{
    assert(rb != NULL);
    assert(src != NULL || len == 0u);

    const size_t head = atomic_load_explicit(&rb->head, memory_order_relaxed);

    if (len > space_from(rb, head)) {
        return false;
    }
    copy_in(rb, head, src, len);
    return true;
}

size_t pl_ringbuf_reserve(pl_ringbuf_t *rb, uint8_t **dst)
{
    assert(rb != NULL);
    assert(dst != NULL);

    const size_t head = atomic_load_explicit(&rb->head, memory_order_relaxed);

    *dst = &rb->buf[head & rb->mask];
    return free_run(rb, head);
}

void pl_ringbuf_commit(pl_ringbuf_t *rb, size_t len)
{
    assert(rb != NULL);

    const size_t head = atomic_load_explicit(&rb->head, memory_order_relaxed);

    /* The consumer may free space meanwhile, which never shortens the region. */
    assert(len <= free_run(rb, head));
    atomic_store_explicit(&rb->head, head + len, memory_order_release);
}

bool pl_ringbuf_get(pl_ringbuf_t *rb, uint8_t *byte)
{
    assert(rb != NULL);
    assert(byte != NULL);

    const size_t tail = atomic_load_explicit(&rb->tail, memory_order_relaxed);

    if (count_from(rb, tail) == 0u) {
        return false;
    }
    *byte = rb->buf[tail & rb->mask];
    atomic_store_explicit(&rb->tail, tail + 1u, memory_order_release);
    return true;
}

size_t pl_ringbuf_read(pl_ringbuf_t *rb, void *dst, size_t len)
{
    assert(rb != NULL);
    assert(dst != NULL || len == 0u);

    const size_t tail = atomic_load_explicit(&rb->tail, memory_order_relaxed);
    const size_t n = min_size(len, count_from(rb, tail));

    copy_out(rb, tail, dst, n);
    return n;
}

size_t pl_ringbuf_peek(const pl_ringbuf_t *rb, const uint8_t **src)
{
    assert(rb != NULL);
    assert(src != NULL);

    const size_t tail = atomic_load_explicit(&rb->tail, memory_order_relaxed);

    *src = &rb->buf[tail & rb->mask];
    return data_run(rb, tail);
}

void pl_ringbuf_consume(pl_ringbuf_t *rb, size_t len)
{
    assert(rb != NULL);

    const size_t tail = atomic_load_explicit(&rb->tail, memory_order_relaxed);

    /* The producer may add data meanwhile, which never shortens the run. */
    assert(len <= data_run(rb, tail));
    atomic_store_explicit(&rb->tail, tail + len, memory_order_release);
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
