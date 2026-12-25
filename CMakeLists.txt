cmake_minimum_required(VERSION 3.30)

# The Nix compiler wrapper otherwise supplies -O2 even for Debug builds.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    string(APPEND CMAKE_CXX_FLAGS_DEBUG_INIT " -Og")
endif()

project(clap VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# The library is header-only for now; keep module scanning out of the build.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

option(CLAP_BUILD_TESTS "Build clap tests" ${PROJECT_IS_TOP_LEVEL})
option(CLAP_BUILD_EXAMPLES "Build clap examples" OFF)
option(CLAP_BUILD_DOCS "Build clap documentation with Doxygen" OFF)
option(CLAP_INSTALL "Generate install rules" ON)
option(CLAP_WERROR "Treat warnings as errors" OFF)

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_VERSION VERSION_LESS 16)
    message(FATAL_ERROR
        "clap requires GCC >= 16 with C++26 reflection support. "
        "Selected compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}. "
        "Clang does not implement P2996 reflection yet.")
endif()

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

if(CLAP_WERROR)
    add_compile_options(-Werror)
endif()

add_library(clap INTERFACE)
add_library(Clap::clap ALIAS clap)

target_compile_features(clap INTERFACE cxx_std_26)
target_compile_options(clap INTERFACE -freflection)

target_include_directories(clap INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

if(CLAP_BUILD_TESTS)
    find_package(Catch2 3 REQUIRED)
    include(Catch)
    enable_testing()
    add_subdirectory(tests)
endif()

if(CLAP_BUILD_EXAMPLES AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/examples/CMakeLists.txt")
    add_subdirectory(examples)
endif()

if(CLAP_BUILD_DOCS)
    add_subdirectory(docs)
endif()

if(CLAP_INSTALL)
    install(TARGETS clap EXPORT ClapTargets)
    install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

    install(EXPORT ClapTargets
        NAMESPACE Clap::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Clap)

    configure_package_config_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/ClapConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/ClapConfig.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Clap)

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/ClapConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion)

    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/ClapConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/ClapConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Clap)
endif()
