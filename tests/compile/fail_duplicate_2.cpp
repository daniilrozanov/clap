#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::long_arg, =clap::long_arg("colour")]] std::optional<bool> color;
    [[=clap::long_arg("no-colour", false)]] bool disable_color;
};
// clang-format on

constexpr clap::settings options{.negative_names = true};
auto probe() { return clap::parse<Bad, options>(std::span<const std::string_view>{}); }
