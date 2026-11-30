execute_process(
    COMMAND "${EXAMPLE}" ${ARGUMENTS}
    RESULT_VARIABLE status
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error)

if(NOT "${status}" STREQUAL "${EXPECTED_EXIT}")
    message(FATAL_ERROR "Expected exit ${EXPECTED_EXIT}, got ${status}:\n${output}\n${error}")
endif()
if(NOT "${error}" STREQUAL "")
    message(FATAL_ERROR "Examples must write to stdout, not stderr:\n${error}")
endif()
if(NOT "${output}" MATCHES "${EXPECTED_OUTPUT}")
    message(FATAL_ERROR "Output did not match ${EXPECTED_OUTPUT}:\n${output}")
endif()
