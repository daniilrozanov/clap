# clap_add_test(<name> <source> [DISABLED | COMPILE_ONLY [EXPECT_FAILURE DIAGNOSTIC <text>]])
#
# Creates a Catch2 executable, or an isolated compile-only CTest probe.
function(clap_add_test name source)
    cmake_parse_arguments(PARSE_ARGV 2 ARG "COMPILE_ONLY;EXPECT_FAILURE;DISABLED" "DIAGNOSTIC" "")
    if(ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "Unknown clap_add_test arguments: ${ARG_UNPARSED_ARGUMENTS}")
    endif()
    if(ARG_COMPILE_ONLY)
        if(ARG_DISABLED)
            message(FATAL_ERROR "DISABLED is only supported for Catch2 tests")
        endif()
        if(ARG_EXPECT_FAILURE AND NOT ARG_DIAGNOSTIC)
            message(FATAL_ERROR "Expected compile failures need a diagnostic substring")
        endif()
        if(NOT CMAKE_DISABLE_PRECOMPILE_HEADERS)
            set(pch_dir "${CMAKE_CURRENT_BINARY_DIR}/compile/pch/$<CONFIG>")
        endif()
        add_test(NAME "${name}"
            COMMAND "${CMAKE_COMMAND}"
                "-DCLAP_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
                "-DCLAP_BINARY_DIR=${CMAKE_CURRENT_BINARY_DIR}/compile/${name}"
                "-DCLAP_CASE_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/${source}"
                "-DCLAP_PCH_DIR=${pch_dir}"
                "-DCLAP_EXPECT_FAILURE=${ARG_EXPECT_FAILURE}"
                "-DCLAP_DIAGNOSTIC=${ARG_DIAGNOSTIC}"
                "-DCLAP_GENERATOR=${CMAKE_GENERATOR}"
                "-DCLAP_GENERATOR_PLATFORM=${CMAKE_GENERATOR_PLATFORM}"
                "-DCLAP_GENERATOR_TOOLSET=${CMAKE_GENERATOR_TOOLSET}"
                "-DCLAP_TOOLCHAIN=${CMAKE_TOOLCHAIN_FILE}"
                "-DCLAP_COMPILER=${CMAKE_CXX_COMPILER}"
                "-DCLAP_BUILD_TYPE=$<CONFIG>"
                "-DCLAP_CXX_FLAGS=${CMAKE_CXX_FLAGS}"
                "-DCLAP_CXX_FLAGS_DEBUG=${CMAKE_CXX_FLAGS_DEBUG}"
                "-DCLAP_CXX_FLAGS_RELEASE=${CMAKE_CXX_FLAGS_RELEASE}"
                "-DCLAP_WERROR=${CLAP_WERROR}"
                -P "${PROJECT_SOURCE_DIR}/cmake/ClapCompileCheck.cmake")
        if(ARG_EXPECT_FAILURE)
            set_tests_properties("${name}" PROPERTIES FIXTURES_REQUIRED clap_compile_environment)
        endif()
        return()
    endif()
    if(ARG_EXPECT_FAILURE OR ARG_DIAGNOSTIC)
        message(FATAL_ERROR "Compile-failure options require COMPILE_ONLY")
    endif()
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE Clap::clap Catch2::Catch2WithMain)
    target_include_directories(${name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    if(ARG_DISABLED)
        catch_discover_tests(${name} TEST_PREFIX "${name}::" PROPERTIES DISABLED TRUE)
    else()
        catch_discover_tests(${name} TEST_PREFIX "${name}::")
    endif()
endfunction()
