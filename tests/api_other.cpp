#include "api_fixture.hpp"

clap::parse_result<api_fixture::Args> api_fixture::parse_elsewhere() { return clap::parse<Args, options>(0, nullptr); }
