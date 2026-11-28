#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::long_arg, =clap::count, =clap::on_repeat(clap::repeat_policy::error)]]
    unsigned verbosity;
};
// clang-format on

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
