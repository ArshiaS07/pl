/**
 * @file  pl_atomic.h
 * @brief PL_ATOMIC(type): an atomic object that one header declares for C and C++ alike.
 *
 * In C it is C11's _Atomic(type). C++ has no such keyword, so there it is std::atomic<type>,
 * which is also what C++23's own <stdatomic.h> makes of _Atomic(type). C++23 asks
 * implementations to give the two the same representation, so that C and C++ code can share the
 * object ([stdatomic.h.syn], recommended practice); GCC and Clang do.
 *
 * Include this header outside extern "C": <atomic> declares templates. avr-gcc comes without
 * <atomic>, so on AVR it serves C only.
 */
#ifndef PL_ATOMIC_H
#define PL_ATOMIC_H

#ifdef __cplusplus
#include <atomic>
#define PL_ATOMIC(type) std::atomic<type>
#else
#include <stdatomic.h>
#define PL_ATOMIC(type) _Atomic(type)
#endif

#endif /* PL_ATOMIC_H */
