#include <clap/clap.h>

// clang-format off
struct Args {
    [[=clap::long_arg]] std::string usage;
    [[=clap::short_arg('H'), =clap::count]] int verbosity;
};
// clang-format on
constexpr clap::settings options{
    .help = false,
    .help_names = {clap::short_arg('H'), clap::long_arg("usage")},
};

auto probe() { return clap::parse<Args, options>(0, nullptr); }
