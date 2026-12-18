# Test assertions, for pl's tests and for the tests of projects that use pl. Not a module, and
# no header check: it belongs in test programs only, which use what it defines.
add_library(pl_check INTERFACE)
add_library(pl::check ALIAS pl_check)
target_include_directories(pl_check INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(pl_check INTERFACE c_std_11)

if(PL_BUILD_TESTS)
    pl_add_test(test_pl_check)
endif()
