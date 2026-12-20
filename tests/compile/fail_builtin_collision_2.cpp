#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::short_arg, =clap::long_arg]] unsigned Verbosity;
};
// clang-format on

constexpr clap::settings options{.help_names = {clap::short_arg('V')}};

auto probe() { return clap::parse<Bad, options>(0, nullptr); }
