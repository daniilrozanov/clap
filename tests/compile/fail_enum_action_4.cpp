#include <clap/clap.h>

enum class Format {
    Text,
    Json
};
// clang-format off
struct Bad {
    [[=clap::short_arg('v'), =clap::short_arg('D', 3), =clap::count]] int verbosity;
    [[=clap::short_arg('D', Format::Json)]] std::optional<Format> format;
};
// clang-format on

auto probe() { return clap::parse<Bad>(0, nullptr); }
