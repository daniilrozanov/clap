#include <clap/clap.h>

enum class Format {
    Text,
    Json
};
// clang-format off
struct Args {
    [[=clap::long_arg("json", Format::Json)]] Format format;
};
// clang-format on
constexpr clap::settings options{
    .version = "app 1",
    .version_names = {clap::long_arg("json")},
};

auto probe() { return clap::parse<Args, options>(std::span<const std::string_view>{}); }
