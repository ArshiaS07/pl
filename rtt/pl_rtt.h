/**
 * @file  pl_rtt.h
 * @brief Output to a debug probe through the memory of the target (RTT).
 *
 * The program writes into a ring in RAM, and the probe reads it while the program runs. No pin and
 * no peripheral is used, and the program never waits for the probe. The requirement is a core whose
 * memory can be read while it runs, for example every Cortex-M.
 *
 * The control block has the layout and the symbol name of SEGGER RTT, with one channel from the
 * target to the probe. Programs that read it are probe-rs (attach, run) and the J-Link RTT Viewer.
 *
 * @code
 * static uint8_t buffer[1024];
 *
 * pl_rtt_init(buffer, sizeof buffer);
 * pl_rtt_write_all("started\n", 8u);
 * @endcode
 *
 * There is one ring per program, since the probe searches for one control block. A program must not
 * contain SEGGER's implementation as well.
 *
 * On cores with a data cache, the buffer and the control block have to be located in memory that is
 * not cached.
 */
#ifndef PL_RTT_H
#define PL_RTT_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes the ring. Its content is discarded.
 *
 * @param buffer  Storage. Used until the end of the program.
 * @param size    Size of the storage in bytes, at least 2. One byte always remains unused.
 */
void pl_rtt_init(void *buffer, size_t size);

/**
 * @brief Writes a block of data, completely or not at all.
 *
 * The function does not wait, also if the probe has set the mode in which the target waits for free
 * space. It is called from one context at a time.
 *
 * @param src  Data. May be NULL if @p len is 0.
 * @param len  Size of the data in bytes.
 * @retval true   All bytes written.
 * @retval false  Insufficient space, or pl_rtt_init() was not called. Nothing written.
 */
bool pl_rtt_write_all(const void *src, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* PL_RTT_H */
