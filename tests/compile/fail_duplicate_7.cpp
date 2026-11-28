#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::short_arg('q'), =clap::long_arg("quiet", 0), =clap::count]] unsigned verbosity;
    [[=clap::short_arg('q', false), =clap::long_arg("color")]] bool color;
};
// clang-format on

auto probe() { return clap::parse<Bad>(0, nullptr); }
