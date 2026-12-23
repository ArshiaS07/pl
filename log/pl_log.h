/**
 * @file  pl_log.h
 * @brief Log messages of an application: one line of text per message, one output per program.
 *
 * @code
 * #define PL_LOG_MODULE "motor"
 * #include "pl_log.h"
 *
 * PL_LOG_WARNING("current %d mA", current);
 * @endcode
 *
 * The line consists of the time in seconds, the level (E, W, I, D), the module and the message:
 *
 *   12.345678 W motor: current 1530 mA
 *
 * It contains no escape sequences for colors. A program on the PC can color it by the level.
 *
 * The output is a function of the application, for example with pl_rtt for a debug probe:
 *
 * @code
 * static bool output(void *ctx, const char *line, size_t len)
 * {
 *     (void)ctx;
 *     return pl_rtt_write_all(line, len);
 * }
 *
 * pl_log_init(&(pl_log_config_t){.output = output, .time_us = time_us});
 * @endcode
 *
 * Loss of messages: a line that the output refuses is counted, and the number of lost lines is
 * logged as soon as the output accepts a line again. A line that exceeds PL_LOG_LINE_SIZE ends with
 * "..." and is counted.
 *
 * Messages are formatted by vsnprintf() on the stack of the caller. The conversions and the size of
 * the code are those of the C library: newlib-nano and avr-libc require a linker option for
 * floating-point values.
 *
 * Messages from interrupts: the lock does not cover the formatting. A message from an interrupt may
 * therefore precede one with an earlier time. With newlib, interrupts must not log floating-point
 * values, since their conversion allocates memory from the heap. The main program may log them.
 *
 * Libraries should not log, but return their errors to the application.
 */
#ifndef PL_LOG_H
#define PL_LOG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Levels, in ascending order of detail. */
typedef enum {
    PL_LOG_LEVEL_NONE,    /**< For PL_LOG_LEVEL only: no messages. */
    PL_LOG_LEVEL_ERROR,   /**< An operation failed. */
    PL_LOG_LEVEL_WARNING, /**< Unexpected, but handled. */
    PL_LOG_LEVEL_INFO,    /**< Normal operation: start, changes of state. */
    PL_LOG_LEVEL_DEBUG,   /**< Details for debugging. */
} pl_log_level_t;

/**
 * @brief Highest level that is compiled.
 *
 * May be defined for a source file before the header is included, or for the program by a compiler
 * option. The arguments of other messages are checked by the compiler but not evaluated.
 */
#ifndef PL_LOG_LEVEL
#define PL_LOG_LEVEL PL_LOG_LEVEL_INFO
#endif

/**
 * @brief Maximum size of a line in bytes, including the line feed and a terminating null character.
 *
 * To change it, define it when pl_log is compiled. The minimum is 64.
 */
#ifndef PL_LOG_LINE_SIZE
#define PL_LOG_LINE_SIZE 128
#endif

/** @brief Configuration of the logger. */
typedef struct {
    /**
     * Transmits or stores a line. Must not wait and must not log.
     *
     * @param ctx   Context pointer.
     * @param line  Text, ends with a line feed. Valid during the call.
     * @param len   Size in bytes.
     * @return false if the line was not accepted. No part of it may have been transmitted.
     */
    bool (*output)(void *ctx, const char *line, size_t len);
    /** Returns the time in microseconds. NULL: lines without time. */
    uint64_t (*time_us)(void *ctx);
    /**
     * Excludes all other contexts that log until unlock() is called with the returned value, for
     * example by disabling interrupts. Active during output() and the update of the counters, not
     * while a message is formatted. NULL, together with unlock: messages come from one context.
     */
    uint32_t (*lock)(void *ctx);
    void (*unlock)(void *ctx, uint32_t state);
    void *ctx; /**< Passed to the functions. */
} pl_log_config_t;

/** @brief Counters since the start of the program, modulo 2^32. */
typedef struct {
    uint32_t lines;     /**< Accepted by the output, including the messages about lost lines. */
    uint32_t lost;      /**< Refused by the output, or written before pl_log_init(). */
    uint32_t truncated; /**< Longer than PL_LOG_LINE_SIZE, or not formatted by the C library. */
} pl_log_stats_t;

/**
 * @brief Sets the output. Must not be called while another context logs.
 *
 * May be called again to change the output. The counters are kept.
 *
 * @param config  Configuration. The structure is copied.
 */
void pl_log_init(const pl_log_config_t *config);

/**
 * @brief Writes a message. Called by the macros.
 *
 * @param level   Level, PL_LOG_LEVEL_ERROR to PL_LOG_LEVEL_DEBUG.
 * @param module  Name of the module.
 * @param format  Format of printf(), without a line feed at the end.
 */
#ifdef __GNUC__
__attribute__((format(printf, 3, 4)))
#endif
void pl_log_write(pl_log_level_t level, const char *module, const char *format, ...);

/** @brief Returns the counters. */
void pl_log_stats(pl_log_stats_t *stats);

/** @name Messages. The arguments are those of printf(). PL_LOG_MODULE has to be defined. */
/** @{ */
#define PL_LOG_ERROR(...)   PL_LOG_AT_(PL_LOG_LEVEL_ERROR, __VA_ARGS__)
#define PL_LOG_WARNING(...) PL_LOG_AT_(PL_LOG_LEVEL_WARNING, __VA_ARGS__)
#define PL_LOG_INFO(...)    PL_LOG_AT_(PL_LOG_LEVEL_INFO, __VA_ARGS__)
#define PL_LOG_DEBUG(...)   PL_LOG_AT_(PL_LOG_LEVEL_DEBUG, __VA_ARGS__)
/** @} */

/* The condition is constant, so that no code is generated for a level that is not compiled. */
#define PL_LOG_AT_(level, ...)                                                                     \
    do {                                                                                           \
        if ((level) <= PL_LOG_LEVEL) {                                                             \
            pl_log_write((level), PL_LOG_MODULE, __VA_ARGS__);                                     \
        }                                                                                          \
    } while (0)

#ifdef __cplusplus
}
#endif

#endif /* PL_LOG_H */
