#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::short_arg('v'), =clap::short_arg('v', 0), =clap::count]] unsigned verbosity;
};
// clang-format on

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
