find_package(Doxygen REQUIRED COMPONENTS doxygen)

configure_file(Doxyfile.in Doxyfile @ONLY)
doxygen_add_docs(clap_docs ALL
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    CONFIG_FILE "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile")

if(CLAP_INSTALL)
    install(DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/html" DESTINATION "${CMAKE_INSTALL_DOCDIR}")
endif()
