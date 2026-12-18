# ATmega128A, avr-gcc with avr-libc. pl builds static libraries only, so CMake's compiler
# check builds a static library instead of linking a program.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR avr)

set(CMAKE_C_COMPILER avr-gcc)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_FLAGS_INIT "-mmcu=atmega128a")
