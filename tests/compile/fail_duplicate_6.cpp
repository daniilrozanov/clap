#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::long_arg("level"), =clap::long_arg("level", 2)]] int value;
};
// clang-format on

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
