/**
 * @file  test_pl_ringbuf_asserts.c
 * @brief The asserts of pl_ringbuf. The case named by argv[1] passes one invalid argument; the
 *        test passes when the assert fires (pl_add_assert_test).
 */
#include "pl_check.h"
#include "pl_ringbuf.h"

#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    const char    *c = argc > 1 ? argv[1] : "";
    pl_ringbuf_t   rb;
    uint8_t        storage[8];
    uint8_t        data[sizeof storage] = {0};
    uint8_t        byte = 0u;
    uint8_t       *dst = NULL;
    const uint8_t *src = NULL;

    pl_check_expect_assert();

    if (strcmp(c, "init_null_rb") == 0) {
        pl_ringbuf_init(NULL, storage, sizeof storage);
    } else if (strcmp(c, "init_null_storage") == 0) {
        pl_ringbuf_init(&rb, NULL, sizeof storage);
    } else if (strcmp(c, "capacity_0") == 0) {
        pl_ringbuf_init(&rb, storage, 0u);
    } else if (strcmp(c, "capacity_6") == 0) {
        pl_ringbuf_init(&rb, storage, 6u);
    } else {
        pl_ringbuf_init(&rb, storage, sizeof storage);
    }
    /* For the past_end cases: both indices at 5, three bytes before the end of the storage. */
    if (strstr(c, "past_end") != NULL) {
        atomic_store(&rb.head, 5u);
        atomic_store(&rb.tail, 5u);
    }

    if (strcmp(c, "put_null_rb") == 0) {
        (void)pl_ringbuf_put(NULL, 0u);
    } else if (strcmp(c, "write_null_rb") == 0) {
        (void)pl_ringbuf_write(NULL, storage, 1u);
    } else if (strcmp(c, "write_null_src") == 0) {
        (void)pl_ringbuf_write(&rb, NULL, 1u);
    } else if (strcmp(c, "write_all_null_rb") == 0) {
        (void)pl_ringbuf_write_all(NULL, storage, 1u);
    } else if (strcmp(c, "write_all_null_src") == 0) {
        (void)pl_ringbuf_write_all(&rb, NULL, 1u);
    } else if (strcmp(c, "read_null_rb") == 0) {
        (void)pl_ringbuf_read(NULL, storage, 1u);
    } else if (strcmp(c, "read_null_dst") == 0) {
        (void)pl_ringbuf_read(&rb, NULL, 1u);
    } else if (strcmp(c, "reserve_null_rb") == 0) {
        (void)pl_ringbuf_reserve(NULL, &dst);
    } else if (strcmp(c, "reserve_null_dst") == 0) {
        (void)pl_ringbuf_reserve(&rb, NULL);
    } else if (strcmp(c, "commit_null_rb") == 0) {
        pl_ringbuf_commit(NULL, 0u);
    } else if (strcmp(c, "commit_past_free") == 0) {
        pl_ringbuf_commit(&rb, sizeof storage + 1u);
    } else if (strcmp(c, "commit_past_end") == 0) {
        pl_ringbuf_commit(&rb, 4u); /* 8 bytes free, 3 of them before the end */
    } else if (strcmp(c, "get_null_rb") == 0) {
        (void)pl_ringbuf_get(NULL, &byte);
    } else if (strcmp(c, "get_null_byte") == 0) {
        (void)pl_ringbuf_get(&rb, NULL);
    } else if (strcmp(c, "peek_null_rb") == 0) {
        (void)pl_ringbuf_peek(NULL, &src);
    } else if (strcmp(c, "peek_null_src") == 0) {
        (void)pl_ringbuf_peek(&rb, NULL);
    } else if (strcmp(c, "consume_null_rb") == 0) {
        pl_ringbuf_consume(NULL, 0u);
    } else if (strcmp(c, "consume_past_data") == 0) {
        pl_ringbuf_consume(&rb, 1u);
    } else if (strcmp(c, "consume_past_end") == 0) {
        (void)pl_ringbuf_write_all(&rb, data, sizeof data);
        pl_ringbuf_consume(&rb, 4u); /* 8 bytes of data, 3 of them before the end */
    } else if (strcmp(c, "count_null_rb") == 0) {
        (void)pl_ringbuf_count(NULL);
    } else if (strcmp(c, "space_null_rb") == 0) {
        (void)pl_ringbuf_space(NULL);
    } else if (strcmp(c, "capacity_null_rb") == 0) {
        (void)pl_ringbuf_capacity(NULL);
    }
    (void)puts("no assertion fired");
    return 1;
}
