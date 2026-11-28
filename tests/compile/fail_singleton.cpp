#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::description("first"), =clap::description("second")]] int value;
};
// clang-format on

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
