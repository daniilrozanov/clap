#include <clap/clap.h>

enum class Format {
    Text,
    Json
};
// clang-format off
struct Bad {
    [[=clap::long_arg("format"), =clap::short_arg('J', Format::Json)]] Format format;
    [[=clap::short_arg('J')]] std::vector<std::string> files;
};
// clang-format on

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
