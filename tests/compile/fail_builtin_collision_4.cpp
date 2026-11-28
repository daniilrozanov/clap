#include <clap/clap.h>

constexpr clap::settings options{
    .help_names = {clap::short_arg('H'), clap::long_arg("info")},
    .version = "app 1",
    .version_names = {clap::short_arg('V'), clap::long_arg("info")},
};
struct Args {};

auto probe() { return clap::parse<Args, options>(std::span<const std::string_view>{}); }
