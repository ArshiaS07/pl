# pl: platform-free C modules. Each module is a folder with its
# headers, sources and tests, and a library target with a namespaced alias, pl::<module>, so a
# project links only the modules it uses. Warnings, sanitizers, header checks and tests apply to
# pl's own build and are never passed on to a project that adds pl as a subdirectory.

cmake_minimum_required(VERSION 3.25)
project(pl VERSION 0.1.0 LANGUAGES C)

# Directory scope: pl's targets only, also when pl is a subdirectory of another project.
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PL_WARNINGS_AS_ERRORS "Treat warnings in pl's own targets as errors" ${PROJECT_IS_TOP_LEVEL})
set(PL_SANITIZERS "" CACHE STRING "Sanitizers for pl's tests, e.g. address,undefined or thread")
option(PL_CHECK_HEADERS "Compile each public header on its own" ${PROJECT_IS_TOP_LEVEL})

if(PROJECT_IS_TOP_LEVEL AND NOT CMAKE_CROSSCOMPILING)
    set(pl_tests_default ON)
else()
    set(pl_tests_default OFF)
endif()
option(PL_BUILD_TESTS "Build pl's tests (host only)" ${pl_tests_default})

# The library is C. Its own host build also compiles the headers as C++, which C++ projects do.
if(PROJECT_IS_TOP_LEVEL AND NOT CMAKE_CROSSCOMPILING)
    set(PL_CXX ON)
    enable_language(CXX)
endif()

# Linked PRIVATE into pl's own targets.
add_library(pl_warnings INTERFACE)
target_compile_options(pl_warnings INTERFACE
    -Wall -Wextra -Wshadow -Wdouble-promotion -Wpedantic -Wconversion
    $<$<COMPILE_LANGUAGE:C>:-Wstrict-prototypes>
    $<$<COMPILE_LANGUAGE:C>:-Wmissing-prototypes>
    $<$<BOOL:${PL_WARNINGS_AS_ERRORS}>:-Werror>)

# pl_add_module(<name> HEADERS <file>... [SOURCES <file>...]), called from the module's folder:
# the library pl_<name>, alias pl::<name>, whose include directory is that folder. Without
# sources the module is header-only (an INTERFACE library). With PL_CHECK_HEADERS, each header
# is also compiled alone, from a generated file that includes only it: this proves the header
# includes what it uses, and is what compiles a header-only module for a cross target. With
# PL_CXX the same is done in C++.
function(pl_add_module name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "HEADERS;SOURCES")
    if(arg_SOURCES)
        add_library(pl_${name} STATIC ${arg_SOURCES})
        target_include_directories(pl_${name} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
        target_compile_features(pl_${name} PUBLIC c_std_11)
        target_link_libraries(pl_${name} PRIVATE pl_warnings)
    else()
        add_library(pl_${name} INTERFACE)
        target_include_directories(pl_${name} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
        target_compile_features(pl_${name} INTERFACE c_std_11)
    endif()
    add_library(pl::${name} ALIAS pl_${name})

    if(PL_CHECK_HEADERS)
        foreach(header IN LISTS arg_HEADERS)
            cmake_path(GET header STEM stem)
            set(sources ${CMAKE_CURRENT_BINARY_DIR}/header_check/${stem}.c)
            if(PL_CXX)
                list(APPEND sources ${CMAKE_CURRENT_BINARY_DIR}/header_check/${stem}.cpp)
            endif()
            foreach(source IN LISTS sources)
                file(CONFIGURE OUTPUT ${source} CONTENT "#include \"${header}\"\n")
            endforeach()
            add_library(${stem}_header_check OBJECT ${sources})
            target_link_libraries(${stem}_header_check PRIVATE pl::${name} pl_warnings)
        endforeach()
    endif()
endfunction()

# pl_add_test(<name> [CXX] [LIBRARIES <target>...]), called from a module's folder: builds
# <name>.c there, or <name>.cpp with CXX, and registers it with CTest. When a target file from the
# embedded-tools repository defined tools::test_support (startup, exit reporting), it is linked
# in, and CTest runs the program on that target through the file's CMAKE_CROSSCOMPILING_EMULATOR.
function(pl_add_test name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "CXX" "" "LIBRARIES")
    if(arg_CXX)
        add_executable(${name} ${name}.cpp)
    else()
        add_executable(${name} ${name}.c)
    endif()
    target_link_libraries(${name} PRIVATE pl::check pl_warnings ${arg_LIBRARIES})
    if(TARGET tools::test_support)
        target_link_libraries(${name} PRIVATE tools::test_support)
    endif()
    add_test(NAME ${name} COMMAND ${name})
endfunction()

# pl_add_assert_test(<name> CASES <case>... [LIBRARIES <target>...]), called from a module's
# folder: builds <name>.c there and registers one test per case, run as `<name> <case>`. Each
# passes when the program prints a failed assertion; the program calls pl_check_expect_assert()
# so that the assert's abort() ends it with a normal exit.
function(pl_add_assert_test name)
    # Host only: the case is chosen by argv, which the target runners do not pass.
    if(CMAKE_CROSSCOMPILING)
        return()
    endif()
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "CASES;LIBRARIES")
    add_executable(${name} ${name}.c)
    target_link_libraries(${name} PRIVATE pl::check pl_warnings ${arg_LIBRARIES})
    foreach(case IN LISTS arg_CASES)
        add_test(NAME ${name}_${case} COMMAND ${name} ${case})
        set_tests_properties(${name}_${case} PROPERTIES
                             PASS_REGULAR_EXPRESSION "Assertion .* failed")
    endforeach()
endfunction()

if(PL_BUILD_TESTS)
    if(PL_SANITIZERS)
        add_compile_options(-fsanitize=${PL_SANITIZERS} -fno-sanitize-recover=all
                            -fno-omit-frame-pointer)
        add_link_options(-fsanitize=${PL_SANITIZERS})
    endif()
    enable_testing()
endif()

add_subdirectory(atomic)
add_subdirectory(check)
add_subdirectory(byteorder)
add_subdirectory(cobs)
add_subdirectory(crc)
add_subdirectory(log)
add_subdirectory(ringbuf)
add_subdirectory(rtt)
