include("${PROJECT_SOURCE_DIR}/cmake/ClapTest.cmake")

clap_add_test(arguments_init arguments_init.cpp)
clap_add_test(checks argument_checks.cpp)
clap_add_test(kebab kebab.cpp)
clap_add_test(longnames longnames.cpp)
clap_add_test(optional optional.cpp)
clap_add_test(positional positional.cpp)
clap_add_test(shortnames shortnames.cpp)
