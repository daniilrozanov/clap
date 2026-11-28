#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::short_arg, =clap::long_arg]] std::vector<std::string> include;
    [[=clap::short_arg, =clap::long_arg]] std::optional<int> iterations;
};
// clang-format on

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
