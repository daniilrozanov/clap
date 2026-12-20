#include <clap/clap.h>

// clang-format off
struct Args {
    [[=clap::short_arg('u'), =clap::long_arg("H")]] int value;
    [[=clap::short_arg('h'), =clap::long_arg("Info")]] bool other;
};
// clang-format on
constexpr clap::settings options{
    .help_names = {clap::short_arg('H'), clap::long_arg("u")},
};

auto probe() { return clap::parse<Args, options>(0, nullptr); }
