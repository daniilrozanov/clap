#include <clap/clap.h>

// clang-format off
struct Args {
    [[=clap::long_arg, =clap::negative_names(true)]] std::optional<bool> color;
};
// clang-format on
constexpr clap::settings options{.help_names = {clap::long_arg("no-color")}};

auto probe() { return clap::parse<Args, options>(0, nullptr); }
