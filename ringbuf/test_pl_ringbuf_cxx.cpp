/**
 * @file  test_pl_ringbuf_cxx.cpp
 * @brief The ring from C++: the C library and this file must agree on where the indices are and
 *        what they hold, or a C++ program would corrupt the ring.
 */
#include "pl_check.h"
#include "pl_ringbuf.h"

#include <cstdint>

int main()
{
    static std::uint8_t storage[8];
    struct {
        pl_ringbuf_t rb;
        std::uint8_t after[16]; /* overwritten if the C side's struct is larger */
    } s{};
    const std::uint8_t in[5] = {1, 2, 3, 4, 5};
    std::uint8_t       out[3] = {};

    for (std::uint8_t &byte : s.after) {
        byte = 0xA5;
    }
    pl_ringbuf_init(&s.rb, storage, sizeof storage);
    PL_CHECK_EQ(pl_ringbuf_write(&s.rb, in, sizeof in), 5u);
    PL_CHECK_EQ(pl_ringbuf_read(&s.rb, out, sizeof out), 3u);
    PL_CHECK_MEM_EQ(out, in, sizeof out);

    PL_CHECK_EQ(s.rb.mask, 7u);
    PL_CHECK_EQ(s.rb.head.load(), 5u);
    PL_CHECK_EQ(s.rb.tail.load(), 3u);
    s.rb.tail.store(4u);
    PL_CHECK_EQ(pl_ringbuf_count(&s.rb), 1u);
    for (const std::uint8_t byte : s.after) {
        PL_CHECK_EQ(byte, 0xA5u);
    }
    return PL_CHECK_RESULT();
}
