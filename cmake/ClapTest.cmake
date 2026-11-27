# clap_add_test(<name> <source>)
#
# Creates a Catch2 test executable and registers every TEST_CASE with CTest.
function(clap_add_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE Clap::clap Catch2::Catch2WithMain)
    target_include_directories(${name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    catch_discover_tests(${name} TEST_PREFIX "${name}::")
endfunction()
