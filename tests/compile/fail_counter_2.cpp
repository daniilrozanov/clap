#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::long_arg, =clap::count]] std::optional<unsigned> verbosity;
};
// clang-format on

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
