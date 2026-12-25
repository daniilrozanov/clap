#include "api_fixture.hpp"

clap::parse_result<api_fixture::Args, api_fixture::options> api_fixture::parse_elsewhere(int argc,
                                                                                         const char *const *argv) {
    return clap::parse<Args, options>(argc, argv);
}
