#include <clap/clap.h>

constexpr clap::settings options{
    .help_names = {clap::short_arg('H'), clap::short_arg('H')},
};
struct Args {};

auto probe() { return clap::parse<Args, options>(0, nullptr); }
