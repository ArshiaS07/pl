/**
 * @file  test_pl_rtt.c
 * @brief pl_rtt with a simulated probe: control block, blocks of all sizes at all positions of the
 *        ring, a full ring in every mode, and the bytes around the storage.
 */
#include "pl_check.h"
#include "pl_rtt.h"
#include "test_pl_rtt_reader.h"

#include <stdint.h>
#include <string.h>

#define SIZE       16u
#define GUARD      4u
#define GUARD_BYTE 0xA5u

static uint8_t memory[GUARD + SIZE + GUARD];

static void setup(void)
{
    memset(memory, GUARD_BYTE, sizeof memory);
    pl_rtt_init(memory + GUARD, SIZE);
}

static void check_guards(void)
{
    for (size_t i = 0; i < GUARD; ++i) {
        PL_CHECK_EQ(memory[i], GUARD_BYTE);
        PL_CHECK_EQ(memory[GUARD + SIZE + i], GUARD_BYTE);
    }
}

/* Must be the first test. */
static void test_before_init(void)
{
    PL_CHECK(!pl_rtt_write_all("a", 1u));
    PL_CHECK_EQ(reader_control.id[0], 0);
}

static void test_control_block(void)
{
    static const char id[16] = "SEGGER RTT";

    setup();
    PL_CHECK_MEM_EQ(reader_control.id, id, sizeof id);
    PL_CHECK_EQ(reader_control.up_count, 1);
    PL_CHECK_EQ(reader_control.down_count, 0);
    PL_CHECK(strcmp(reader_control.up.name, "Terminal") == 0);
    PL_CHECK(reader_control.up.buffer == (char *)memory + GUARD);
    PL_CHECK_EQ(reader_control.up.size, SIZE);
    PL_CHECK_EQ(reader_control.up.write, 0u);
    PL_CHECK_EQ(reader_control.up.read, 0u);
    PL_CHECK_EQ(reader_control.up.flags, 0u);

    /* Initialized again: the content is discarded. */
    PL_CHECK(pl_rtt_write_all("abc", 3u));
    reader_control.up.read = 2u;
    reader_control.up.flags = 2u;
    reader_control.down_count = 1;
    setup();
    PL_CHECK_MEM_EQ(reader_control.id, id, sizeof id);
    PL_CHECK_EQ(reader_control.down_count, 0);
    PL_CHECK_EQ(reader_control.up.write, 0u);
    PL_CHECK_EQ(reader_control.up.read, 0u);
    PL_CHECK_EQ(reader_control.up.flags, 0u);
}

static void test_smallest_ring(void)
{
    char out[2] = {0};

    pl_rtt_init(memory + GUARD, 2u);
    for (int i = 0; i < 3; ++i) {
        PL_CHECK(!pl_rtt_write_all("ab", 2u));
        PL_CHECK(pl_rtt_write_all("c", 1u));
        PL_CHECK(!pl_rtt_write_all("d", 1u));
        PL_CHECK_EQ(reader_read(out, sizeof out), 1u);
        PL_CHECK_EQ(out[0], 'c');
    }
}

/* Writes a block of each size at each position, with each number of bytes already in the ring. */
static void test_blocks(void)
{
    for (unsigned mode = 0; mode < 3u; ++mode) {
        for (unsigned start = 0; start < SIZE; ++start) {
            for (unsigned used = 0; used < SIZE; ++used) {
                for (unsigned len = 0; len <= SIZE + 1u; ++len) {
                    char           in[2u * SIZE + 1u];
                    char           out[2u * SIZE + 1u];
                    const bool     fits = used + len <= SIZE - 1u;
                    const unsigned expected = used + (fits ? len : 0u);

                    for (size_t i = 0; i < sizeof in; ++i) {
                        in[i] = (char)(i + 1u);
                    }
                    setup();
                    reader_control.up.flags = mode;
                    reader_control.up.write = start;
                    reader_control.up.read = start;
                    PL_CHECK(pl_rtt_write_all(in, used));
                    PL_CHECK_EQ(pl_rtt_write_all(in + used, len), fits);
                    PL_CHECK(reader_control.up.write < SIZE);
                    PL_CHECK_EQ(reader_read(out, sizeof out), expected);
                    PL_CHECK_MEM_EQ(out, in, expected);
                    check_guards();
                }
            }
        }
    }
    PL_CHECK(pl_rtt_write_all(NULL, 0u));
}

int main(void)
{
    test_before_init();
    test_control_block();
    test_smallest_ring();
    test_blocks();
    return PL_CHECK_RESULT();
}
