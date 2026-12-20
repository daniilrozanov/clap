find_package(Doxygen REQUIRED COMPONENTS doxygen)
find_path(DOXYGEN_AWESOME_DIR doxygen-awesome-sidebar-only.css
    PATH_SUFFIXES share/doxygen-awesome-css REQUIRED)

configure_file(Doxyfile.in Doxyfile @ONLY)
doxygen_add_docs(clap_docs ALL
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    CONFIG_FILE "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile")

add_custom_command(TARGET clap_docs POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_SOURCE_DIR}/member-index.cmake"
    VERBATIM)

if(CLAP_INSTALL)
    install(DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/html" DESTINATION "${CMAKE_INSTALL_DOCDIR}")
endif()
