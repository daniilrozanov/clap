#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::short_arg('v'), =clap::short_arg('d', 3), =clap::count]] unsigned verbosity;
    [[=clap::short_arg, =clap::long_arg]] std::optional<int> depth;
};
// clang-format on

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
