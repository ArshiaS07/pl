# pl

Small C building blocks for embedded and host code, free of any platform: no
HAL, no registers, no operating-system calls. Each module does one job,
depends only on the C standard library, and is a build target of its own, so
a project takes only the modules it uses. The headers serve C11 and C++20.

## Modules

Each module is a folder with its headers, sources and tests.

| Module | Target | What it does |
|---|---|---|
| `atomic` | `pl::atomic` | An atomic object declared in one header for C and C++ |
| `byteorder` | `pl::byteorder` | Values in byte buffers, little- or big-endian, at any alignment |
| `cobs` | `pl::cobs` | Consistent Overhead Byte Stuffing: messages without 0x00 bytes, and a decoder for streams of them |
| `crc` | `pl::crc` | CRCs of width 1 to 32, described by the standard parameter model |
| `log` | `pl::log` | Log messages of an application, one line of text each, to an output of its choice; lost lines are counted and reported |
| `ringbuf` | `pl::ringbuf` | A byte ring buffer for one producer and one consumer (an interrupt and the main loop, or two threads), without locks |
| `rtt` | `pl::rtt` | Output to a debug probe through the memory of the target, in the layout of SEGGER RTT |

## What belongs here

A module joins `pl` when it has no platform code, does one job, has a project
that uses it, and stands alone. Drivers, serial ports and timers belong
elsewhere.

## Build and test

Clone with `--recurse-submodules` (or run `git submodule update --init` in a
clone): the toolchain files and the target test support come from the
`embedded-tools` repository, in `external/embedded-tools`.

CMake 3.25 or later and Ninja. Each workflow preset configures, builds and,
where it says so, runs the tests:

```sh
cmake --workflow --preset host         # GCC, AddressSanitizer + UBSan, tests
cmake --workflow --preset host-clang   # Clang, the same
cmake --workflow --preset host-tsan    # GCC, ThreadSanitizer, tests
cmake --workflow --preset cortex-m4    # arm-none-eabi-gcc, STM32F4, build only
cmake --workflow --preset avr          # avr-gcc, ATmega128A, build only
cmake --workflow --preset stm32f407    # the tests on an STM32F407 board, through the debug probe and probe-rs
cmake --workflow --preset avr-sim      # the tests on an AVR in simavr (ATmega1284P)
cmake --workflow --preset tidy         # clang-tidy on every file
```

Formatting and file checks run on every commit through pre-commit
(`pre-commit install` once per clone).

## Use in a project

Add `pl` as a git submodule and link the modules you need:

```cmake
if(NOT TARGET pl::check)
    add_subdirectory(external/pl)
endif()
target_link_libraries(app PRIVATE pl::<module>)
```

Inside a project that already provides `pl`, the `if` keeps a second copy out.
Warnings, sanitizers and tests stay with `pl`'s own build.

`pl::check` (`check/pl_check.h`) holds the assertions `pl`'s tests use; the
tests of other projects can use it too.

## Licence

MIT (`LICENSE`).

Parts of this repository are written with Claude Code, under the author's
direction and review.
