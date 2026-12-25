set(configure_command
    "${CMAKE_COMMAND}"
    -S "${CLAP_SOURCE_DIR}/tests/compile"
    -B "${CLAP_BINARY_DIR}"
    -G "${CLAP_GENERATOR}"
    "-DCLAP_SOURCE_DIR=${CLAP_SOURCE_DIR}"
    "-DCLAP_CASE_SOURCE=${CLAP_CASE_SOURCE}"
    "-DCLAP_PCH_DIR=${CLAP_PCH_DIR}"
    "-DCLAP_EXPECT_FAILURE=${CLAP_EXPECT_FAILURE}"
    "-DCMAKE_CXX_COMPILER=${CLAP_COMPILER}"
    "-DCMAKE_BUILD_TYPE=${CLAP_BUILD_TYPE}"
    "-DCMAKE_CXX_FLAGS=${CLAP_CXX_FLAGS}"
    "-DCMAKE_CXX_FLAGS_DEBUG=${CLAP_CXX_FLAGS_DEBUG}"
    "-DCMAKE_CXX_FLAGS_RELEASE=${CLAP_CXX_FLAGS_RELEASE}"
    "-DCLAP_WERROR=${CLAP_WERROR}")
if(CLAP_GENERATOR_PLATFORM)
    list(APPEND configure_command -A "${CLAP_GENERATOR_PLATFORM}")
endif()
if(CLAP_GENERATOR_TOOLSET)
    list(APPEND configure_command -T "${CLAP_GENERATOR_TOOLSET}")
endif()
if(CLAP_TOOLCHAIN)
    list(APPEND configure_command "-DCMAKE_TOOLCHAIN_FILE=${CLAP_TOOLCHAIN}")
endif()
execute_process(COMMAND ${configure_command}
    RESULT_VARIABLE configured OUTPUT_VARIABLE output ERROR_VARIABLE errors)
if(NOT configured EQUAL 0)
    message(FATAL_ERROR "Compile-test configuration failed:\n${output}\n${errors}")
endif()
execute_process(
    COMMAND "${CMAKE_COMMAND}" --build "${CLAP_BINARY_DIR}"
        --config "${CLAP_BUILD_TYPE}" --target clap_compile_probe
    RESULT_VARIABLE compiled OUTPUT_VARIABLE output ERROR_VARIABLE errors)
if(CLAP_EXPECT_FAILURE)
    if(compiled EQUAL 0)
        message(FATAL_ERROR "Invalid schema unexpectedly compiled: ${CLAP_CASE_SOURCE}")
    endif()
    string(FIND "${output}\n${errors}" "${CLAP_DIAGNOSTIC}" diagnostic_index)
    if(diagnostic_index EQUAL -1)
        message(FATAL_ERROR
            "Compilation failed for the wrong reason; expected '${CLAP_DIAGNOSTIC}':\n${output}\n${errors}")
    endif()
elseif(NOT compiled EQUAL 0)
    message(FATAL_ERROR "Valid compile probe failed:\n${output}\n${errors}")
endif()
