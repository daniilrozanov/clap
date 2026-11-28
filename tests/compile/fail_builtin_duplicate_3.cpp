#include <clap/clap.h>

constexpr clap::settings options{
    .version = "app 1",
    .version_names = {clap::short_arg('V'), clap::short_arg('V')},
};
struct Args {};

auto probe() { return clap::parse<Args, options>(0, nullptr); }
