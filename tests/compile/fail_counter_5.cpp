#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::short_arg('v'), =clap::count]] signed char verbosity;
};
// clang-format on

auto probe() { return clap::parse<Bad>(0, nullptr); }
