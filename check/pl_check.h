/**
 * @file  pl_check.h
 * @brief Test assertions for host tests. A failed check prints its location and the test
 *        goes on; main() returns PL_CHECK_RESULT().
 *
 * A test program is one translation unit: the failure count is a static variable of this
 * header.
 */
#ifndef PL_CHECK_H
#define PL_CHECK_H

#include <stdio.h>

static int pl_check_failures;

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
            (void)fprintf(stderr,                                                                  \
                          "%s:%d: PL_CHECK_EQ(%s, %s) failed: %llu (0x%llx) != %llu (0x%llx)\n",   \
                          __FILE__, __LINE__, #actual, #expected, pl_a_, pl_a_, pl_e_, pl_e_);     \
            ++pl_check_failures;                                                                   \
        }                                                                                          \
    } while (0)

/** Exit status for main(): 0 if every check passed, 1 otherwise. */
#define PL_CHECK_RESULT() (pl_check_failures == 0 ? 0 : 1)

#endif /* PL_CHECK_H */
