/**
 * @file  pl_check.h
 * @brief Test assertions, for tests on the host and on targets. A failed check prints its
 *        location and the test goes on; main() returns PL_CHECK_RESULT().
 *
 * A test program is one translation unit: the failure count is a static variable of this
 * header.
 */
#ifndef PL_CHECK_H
#define PL_CHECK_H

#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int pl_check_failures;

/* Assert tests run on the host only; a C library without SIGABRT (avr-libc) gets no helper. */
#ifdef SIGABRT

/** SIGABRT handler of pl_check_expect_assert(). */
static inline void pl_check_exit_on_abort_(int sig)
{
    (void)sig;
    _Exit(0);
}

/**
 * For a program that tests an assert. A failed assert prints its message and calls abort();
 * CTest fails a test that ends by a signal whatever it printed, so this makes SIGABRT end the
 * program with exit status 0, and CTest judges the test by the assertion message alone
 * (pl_add_assert_test). Call it first in main().
 */
static inline void pl_check_expect_assert(void)
{
    (void)signal(SIGABRT, pl_check_exit_on_abort_);
}

#endif /* SIGABRT */

/** Prints a label and n bytes in hexadecimal to stderr; used by PL_CHECK_MEM_EQ. */
static inline void pl_check_print_bytes_(const char *label, const void *p, size_t n)
{
    const unsigned char *b = (const unsigned char *)p;
    (void)fprintf(stderr, "    %s", label);
    for (size_t i = 0; i < n; ++i) {
        (void)fprintf(stderr, " %02X", (unsigned)b[i]);
    }
    (void)fputc('\n', stderr);
}

/**
 * Prints v to stderr in decimal and in hexadecimal; used by PL_CHECK_EQ. Digit by digit, because
 * avr-libc's printf stops at the ll length modifier (its stdio.h, notes on vfprintf).
 */
static inline void pl_check_print_ull_(unsigned long long v)
{
    char               digits[20];
    size_t             n = 0;
    unsigned long long x = v;

    do {
        digits[n++] = (char)('0' + (int)(x % 10u));
        x /= 10u;
    } while (x != 0u);
    while (n > 0u) {
        (void)fputc(digits[--n], stderr);
    }
    (void)fputs(" (0x", stderr);
    x = v;
    do {
        digits[n++] = "0123456789abcdef"[x & 0xFu];
        x >>= 4;
    } while (x != 0u);
    while (n > 0u) {
        (void)fputc(digits[--n], stderr);
    }
    (void)fputc(')', stderr);
}

/** Fails if cond is false. */
#define PL_CHECK(cond)                                                                             \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            (void)fprintf(stderr, "%s:%d: PL_CHECK(%s) failed\n", __FILE__, __LINE__, #cond);      \
            ++pl_check_failures;                                                                   \
        }                                                                                          \
    } while (0)

/**
 * Fails if two integers differ. Both are compared and printed as unsigned long long, in
 * decimal and hexadecimal; a negative value prints as its two's-complement bit pattern.
 */
#define PL_CHECK_EQ(actual, expected)                                                              \
    do {                                                                                           \
        const unsigned long long pl_a_ = (unsigned long long)(actual);                             \
        const unsigned long long pl_e_ = (unsigned long long)(expected);                           \
        if (pl_a_ != pl_e_) {                                                                      \
            (void)fprintf(stderr, "%s:%d: PL_CHECK_EQ(%s, %s) failed: ", __FILE__, __LINE__,       \
                          #actual, #expected);                                                     \
            pl_check_print_ull_(pl_a_);                                                            \
            (void)fputs(" != ", stderr);                                                           \
            pl_check_print_ull_(pl_e_);                                                            \
            (void)fputc('\n', stderr);                                                             \
            ++pl_check_failures;                                                                   \
        }                                                                                          \
    } while (0)

/** Fails if the first len bytes of two buffers differ; prints both in hexadecimal. */
#define PL_CHECK_MEM_EQ(actual, expected, len)                                                     \
    do {                                                                                           \
        const void  *pl_ma_ = (actual);                                                            \
        const void  *pl_me_ = (expected);                                                          \
        const size_t pl_mn_ = (len);                                                               \
        if (memcmp(pl_ma_, pl_me_, pl_mn_) != 0) {                                                 \
            (void)fprintf(stderr, "%s:%d: PL_CHECK_MEM_EQ(%s, %s, %s) failed\n", __FILE__,         \
                          __LINE__, #actual, #expected, #len);                                     \
            pl_check_print_bytes_("actual:  ", pl_ma_, pl_mn_);                                    \
            pl_check_print_bytes_("expected:", pl_me_, pl_mn_);                                    \
            ++pl_check_failures;                                                                   \
        }                                                                                          \
    } while (0)

/**
 * Exit status for main(): 0 if every check passed, 1 otherwise. A function rather than an
 * expression, so that pl_check_failures counts as used in a program that includes this header
 * but runs no check (an assert test).
 */
static inline int pl_check_result_(void)
{
    return pl_check_failures == 0 ? 0 : 1;
}

/** Exit status for main(): 0 if every check passed, 1 otherwise. */
#define PL_CHECK_RESULT() pl_check_result_()

#endif /* PL_CHECK_H */
