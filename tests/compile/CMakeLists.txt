cmake_minimum_required(VERSION 3.30)
project(clap_compile_check LANGUAGES CXX)

set(CLAP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CLAP_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CLAP_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory("${CLAP_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/clap")
add_library(clap_compile_probe OBJECT "${CLAP_CASE_SOURCE}")
target_link_libraries(clap_compile_probe PRIVATE Clap::clap)
