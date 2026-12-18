# pl: platform-free C modules. Each module is a library target with a
# namespaced alias, pl::<module>, so a project links only the modules it uses. Warnings,
# sanitizers and tests apply to pl's own targets and are never passed on to a project that
# adds pl as a subdirectory.

cmake_minimum_required(VERSION 3.25)
project(pl VERSION 0.1.0 LANGUAGES C)

# Directory scope: pl's targets only, also when pl is a subdirectory of another project.
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(PL_WARNINGS_AS_ERRORS "Treat warnings in pl's own targets as errors" ${PROJECT_IS_TOP_LEVEL})
set(PL_SANITIZERS "" CACHE STRING "Sanitizers for pl's tests, e.g. address,undefined or thread")

if(PROJECT_IS_TOP_LEVEL AND NOT CMAKE_CROSSCOMPILING)
    set(pl_tests_default ON)
else()
    set(pl_tests_default OFF)
endif()
option(PL_BUILD_TESTS "Build pl's tests (host only)" ${pl_tests_default})

# Linked PRIVATE into pl's own targets.
add_library(pl_warnings INTERFACE)
target_compile_options(pl_warnings INTERFACE
    -Wall -Wextra -Wshadow -Wdouble-promotion -Wpedantic -Wstrict-prototypes
    -Wmissing-prototypes
    $<$<BOOL:${PL_WARNINGS_AS_ERRORS}>:-Werror>)

# Test assertions, for pl's tests and for the tests of projects that use pl. Not a module.
add_library(pl_check INTERFACE)
add_library(pl::check ALIAS pl_check)
target_include_directories(pl_check INTERFACE check)
target_compile_features(pl_check INTERFACE c_std_11)

if(PL_BUILD_TESTS)
    if(PL_SANITIZERS)
        add_compile_options(-fsanitize=${PL_SANITIZERS} -fno-sanitize-recover=all
                            -fno-omit-frame-pointer)
        add_link_options(-fsanitize=${PL_SANITIZERS})
    endif()
    enable_testing()
    add_subdirectory(tests)
endif()
