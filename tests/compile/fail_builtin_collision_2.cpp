#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::short_arg, =clap::long_arg]] unsigned Verbosity;
};
// clang-format on

constexpr clap::settings options{
    .help = false,
    .help_names = {},
    .version = "app 1.2.3",
    .version_names = {clap::short_arg('V'), clap::long_arg("release")},
};

auto probe() { return clap::parse<Bad, options>(std::span<const std::string_view>{}); }
