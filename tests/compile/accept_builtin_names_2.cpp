#include <clap/clap.h>

enum class Format {
    Text,
    Json
};
// clang-format off
struct Args {
    [[=clap::long_arg]] std::string usage;
    [[=clap::short_arg('H'), =clap::count]] int verbosity;
    [[=clap::long_arg("release", Format::Json)]] Format format;
    [[=clap::short_arg('V')]] int value;
};
// clang-format on
constexpr clap::settings options{
    .help = false,
    .help_names = {clap::short_arg('H'), clap::long_arg("usage")},
    .version_names = {clap::short_arg('V'), clap::long_arg("release")},
};

auto probe() { return clap::parse<Args, options>(std::span<const std::string_view>{}); }
