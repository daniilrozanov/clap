#include <clap/clap.h>

constexpr clap::settings options{
    .help_names = {clap::short_arg('X'), clap::long_arg("usage")},
    .version = "app 1",
    .version_names = {clap::short_arg('X'), clap::long_arg("release")},
};
struct Args {};

auto probe() { return clap::parse<Args, options>(0, nullptr); }
