/**
 * @file  test_pl_ringbuf_asserts.c
 * @brief The asserts of pl_ringbuf. The case named by argv[1] passes one invalid argument; the
 *        test passes when the assert fires (pl_add_assert_test).
 */
#include "pl_check.h"
#include "pl_ringbuf.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    const char  *c = argc > 1 ? argv[1] : "";
    pl_ringbuf_t rb;
    uint8_t      storage[8];
    uint8_t      byte = 0u;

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

    if (strcmp(c, "put_null_rb") == 0) {
        (void)pl_ringbuf_put(NULL, 0u);
    } else if (strcmp(c, "get_null_rb") == 0) {
        (void)pl_ringbuf_get(NULL, &byte);
    } else if (strcmp(c, "get_null_byte") == 0) {
        (void)pl_ringbuf_get(&rb, NULL);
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
