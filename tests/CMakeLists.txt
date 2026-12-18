# Host tests: one executable per test file, run by CTest.

# pl_add_test(<name> [LIBRARIES <targets>...]): builds <name>.c and registers it as a test.
function(pl_add_test name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "LIBRARIES")
    add_executable(${name} ${name}.c)
    target_link_libraries(${name} PRIVATE pl::check pl_warnings ${arg_LIBRARIES})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

pl_add_test(test_check)
