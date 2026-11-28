#include <clap/clap.h>

enum class Format {
    Text,
    Json
};
// clang-format off
struct Child {
    [[=clap::long_arg("release", Format::Json)]] Format format;
    [[=clap::short_arg('v'), =clap::short_arg('V', 3), =clap::count]] int verbosity;
};
struct Root {
    [[=clap::subcommand]] std::variant<std::monostate, Child> command;
};
// clang-format on
constexpr clap::settings options{
    .version = "app 1",
    .version_names = {clap::short_arg('V'), clap::long_arg("release")},
};

auto probe() { return clap::parse<Root, options>(0, nullptr); }
