#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::short_arg('v'), =clap::long_arg("debug", 3), =clap::count]] unsigned verbosity;
    [[=clap::long_arg("debug")]] std::string log_file;
};
// clang-format on

auto probe() { return clap::parse<Bad>(0, nullptr); }
