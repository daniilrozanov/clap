#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::short_arg('a'), =clap::long_arg("output")]] std::string first;
    [[=clap::short_arg('b'), =clap::long_arg("output")]] std::optional<int> second;
};
// clang-format on

auto probe() { return clap::parse<Bad>(0, nullptr); }
