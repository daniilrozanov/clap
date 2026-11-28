#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::count]] unsigned verbosity;
};
// clang-format on

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
