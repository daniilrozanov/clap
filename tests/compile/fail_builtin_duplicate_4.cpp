#include <clap/clap.h>

constexpr clap::settings options{
    .version = "app 1",
    .version_names = {clap::long_arg("release"), clap::long_arg("release")},
};
struct Args {};

auto probe() { return clap::parse<Args, options>(std::span<const std::string_view>{}); }
