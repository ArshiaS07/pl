/**
 * @file  pl_ringbuf.h
 * @brief A byte ring buffer for one producer and one consumer, without locks: an interrupt
 *        handler and the main loop, or two threads.
 *
 * The caller provides the storage. Its size, the capacity, is a power of two. Two indices count
 * the bytes ever written (head) and ever read (tail). They run freely and wrap through SIZE_MAX;
 * unsigned arithmetic is modulo 2^N (C11 6.2.5p9), so the ring holds head - tail bytes even
 * across the wrap, and the byte with index i is at storage[i & (capacity - 1)]. Every power of
 * two that fits a size_t works as a capacity: head - tail never exceeds it, so a full ring and
 * an empty one stay distinct.
 *
 * One context produces and one consumes. Only the producer stores head, after writing the
 * bytes, with release order; the consumer loads head with acquire order before it reads them.
 * Only the consumer stores tail, after reading, with release order; the producer loads tail
 * with acquire order before it reuses that space. A role may move to another context when the
 * hand-over is itself ordered (a thread join, or an interrupt disabled before the main loop
 * takes over).
 *
 *   producer      pl_ringbuf_put(), pl_ringbuf_write(), pl_ringbuf_write_all(),
 *                 pl_ringbuf_reserve() and pl_ringbuf_commit()
 *   consumer      pl_ringbuf_get(), pl_ringbuf_read(),
 *                 pl_ringbuf_peek() and pl_ringbuf_consume()
 *   either side   pl_ringbuf_count(), pl_ringbuf_space(), pl_ringbuf_capacity()
 *
 * A block written or read in one call is published with one index store: the other side sees
 * all of it or none of it.
 *
 * Fixed-size items: pl_ringbuf_write_all() with the size of the item writes one item or nothing. If
 * nothing else is written, the ring holds whole items only, and pl_ringbuf_read() with the same size
 * reads one item or nothing. The item size need not divide the capacity.
 *
 * reserve and commit let the producer fill the ring in place (a DMA transfer in, a formatter);
 * peek and consume let the consumer use the bytes in place (a DMA transfer out, a parser). A
 * region is contiguous, so near the end of the storage it is shorter than the free space or the
 * data; the next call gives the rest, from the start of the storage.
 *
 * pl_ringbuf_init() must not run while either side uses the ring.
 *
 * On AVR, avr-gcc compiles the atomic accesses to the 16-bit indices into calls to
 * __atomic_load_2 and __atomic_store_2, which avr-libc does not provide: the program links its
 * own (the embedded-tools repository has them, in targets/avr/atomic.c).
 *
 * The header serves C and C++ (pl_atomic.h). Every function asserts that its pointers are not NULL.
 */
#ifndef PL_RINGBUF_H
#define PL_RINGBUF_H

#include "pl_atomic.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** A ring. Its fields belong to the functions below. */
typedef struct {
    uint8_t *buf;           /**< storage, capacity bytes */
    size_t   mask;          /**< capacity - 1 */
    PL_ATOMIC(size_t) head; /**< bytes ever written; stored only by the producer */
    PL_ATOMIC(size_t) tail; /**< bytes ever read; stored only by the consumer */
} pl_ringbuf_t;

/** Sets up rb, empty, on capacity bytes at storage. capacity is a power of two. */
void pl_ringbuf_init(pl_ringbuf_t *rb, uint8_t *storage, size_t capacity);

/** Producer: appends byte. Returns false, and changes nothing, if the ring is full. */
bool pl_ringbuf_put(pl_ringbuf_t *rb, uint8_t byte);

/**
 * Producer: appends as many of the len bytes at src as fit, from the first. Returns how many.
 * src may be NULL when len is 0.
 */
size_t pl_ringbuf_write(pl_ringbuf_t *rb, const void *src, size_t len);

/**
 * Producer: appends the len bytes at src if all of them fit. Returns false, and changes nothing,
 * otherwise. src may be NULL when len is 0.
 */
bool pl_ringbuf_write_all(pl_ringbuf_t *rb, const void *src, size_t len);

/**
 * Producer: the largest contiguous free region, from where the next byte goes. Sets *dst to its
 * start and returns its length, 0 if the ring is full. Write into it, then pl_ringbuf_commit().
 */
size_t pl_ringbuf_reserve(pl_ringbuf_t *rb, uint8_t **dst);

/**
 * Producer: publishes the first len bytes of the region pl_ringbuf_reserve() gave. len is at
 * most that region's length.
 */
void pl_ringbuf_commit(pl_ringbuf_t *rb, size_t len);

/**
 * Consumer: takes the oldest byte into *byte. Returns false, and changes nothing, if the ring is
 * empty.
 */
bool pl_ringbuf_get(pl_ringbuf_t *rb, uint8_t *byte);

/**
 * Consumer: takes up to len of the oldest bytes into dst. Returns how many. dst may be NULL when
 * len is 0.
 */
size_t pl_ringbuf_read(pl_ringbuf_t *rb, void *dst, size_t len);

/**
 * Consumer: the largest contiguous run of data, from the oldest byte. Sets *src to its start and
 * returns its length, 0 if the ring is empty. Use the bytes, then pl_ringbuf_consume().
 */
size_t pl_ringbuf_peek(const pl_ringbuf_t *rb, const uint8_t **src);

/**
 * Consumer: releases the first len bytes of the run pl_ringbuf_peek() gave. len is at most that
 * run's length.
 */
void pl_ringbuf_consume(pl_ringbuf_t *rb, size_t len);

/**
 * Bytes in the ring: at least this many when the consumer asks (only it removes bytes), at most
 * this many when the producer asks.
 */
size_t pl_ringbuf_count(const pl_ringbuf_t *rb);

/**
 * Free bytes, the capacity minus the count: at least this many when the producer asks (only it
 * adds bytes), at most this many when the consumer asks.
 */
size_t pl_ringbuf_space(const pl_ringbuf_t *rb);

/** The capacity given to pl_ringbuf_init(). */
size_t pl_ringbuf_capacity(const pl_ringbuf_t *rb);

#ifdef __cplusplus
}
#endif

#endif /* PL_RINGBUF_H */
