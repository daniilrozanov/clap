cmake_minimum_required(VERSION 3.30)
project(clap_compile_check LANGUAGES CXX)

set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CLAP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CLAP_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CLAP_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory("${CLAP_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/clap")
add_library(clap_compile_probe OBJECT "${CLAP_CASE_SOURCE}")
target_link_libraries(clap_compile_probe PRIVATE Clap::clap)
if(CLAP_EXPECT_FAILURE)
    target_compile_options(clap_compile_probe PRIVATE -Wfatal-errors)
endif()

if(NOT CLAP_PCH_DIR)
    return()
endif()

# GCC looks for <include>.gch before the original header. Unlike a forced
# include, this preserves each probe's choice of first header.
if(CLAP_CASE_SOURCE STREQUAL "${CMAKE_CURRENT_SOURCE_DIR}/accept_header.cpp")
    file(MAKE_DIRECTORY "${CLAP_PCH_DIR}/clap")
    foreach(name IN ITEMS clap parse)
        set(header "${CLAP_SOURCE_DIR}/include/clap/${name}.h")
        add_library(${name}_pch OBJECT "${header}")
        set_source_files_properties("${header}" PROPERTIES LANGUAGE CXX COMPILE_OPTIONS "-x;c++-header")
        target_link_libraries(${name}_pch PRIVATE Clap::clap)
        add_custom_target(publish_${name}_pch
            COMMAND "${CMAKE_COMMAND}" -E create_symlink
                "$<TARGET_OBJECTS:${name}_pch>" "${CLAP_PCH_DIR}/clap/${name}.h.gch"
            DEPENDS ${name}_pch VERBATIM)
        add_dependencies(clap_compile_probe publish_${name}_pch)
    endforeach()
elseif(CLAP_EXPECT_FAILURE)
    target_include_directories(clap_compile_probe BEFORE PRIVATE "${CLAP_PCH_DIR}")
    target_compile_options(clap_compile_probe PRIVATE -Werror=invalid-pch)
    # GCC omits PCH inputs from the depfile of an unexpectedly successful probe.
    set_source_files_properties("${CLAP_CASE_SOURCE}" PROPERTIES OBJECT_DEPENDS
        "${CLAP_PCH_DIR}/clap/clap.h.gch;${CLAP_PCH_DIR}/clap/parse.h.gch")
endif()
