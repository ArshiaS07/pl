# STM32F4 (Cortex-M4F with single-precision FPU), GNU Arm toolchain. pl builds static
# libraries only, so CMake's compiler check builds a static library instead of linking a
# program, which would need a startup file and a linker script.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard")
