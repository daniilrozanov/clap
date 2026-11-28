#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::short_arg, =clap::short_arg('v', false), =clap::long_arg]]
    std::optional<bool> verbose;
};
// clang-format on

auto probe() { return clap::parse<Bad>(0, nullptr); }
