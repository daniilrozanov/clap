# clap_add_test(<name> <source> [NO_MAIN] [LIBRARIES <targets>...])
#
# Creates an executable test target and registers it with CTest. Sources
# without their own main() are linked with the shared stub main.
function(clap_add_test name source)
    cmake_parse_arguments(ARG "NO_MAIN" "" "LIBRARIES" ${ARGN})

    set(sources "${source}")
    if(ARG_NO_MAIN)
        list(APPEND sources "${CLAP_TEST_STUB_MAIN}")
    endif()

    add_executable(${name} ${sources})
    target_link_libraries(${name} PRIVATE Clap::clap ${ARG_LIBRARIES})
    add_test(NAME ${name} COMMAND ${name})
endfunction()
