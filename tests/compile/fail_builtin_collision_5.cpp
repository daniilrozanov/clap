#include <clap/clap.h>

// clang-format off
struct Args {
    [[=clap::short_arg('v'), =clap::short_arg('D', 3), =clap::count]] int verbosity;
};
// clang-format on
constexpr clap::settings options{.help_names = {clap::short_arg('D')}};

auto probe() { return clap::parse<Args, options>(0, nullptr); }
