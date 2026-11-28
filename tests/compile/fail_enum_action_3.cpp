#include <clap/clap.h>

enum class Format {
    Text,
    Json
};
// clang-format off
struct Bad {
    [[=clap::short_arg('v'), =clap::long_arg("debug", 3), =clap::count]] int verbosity;
    [[=clap::long_arg("debug", Format::Json)]] Format format;
};
// clang-format on

auto probe() { return clap::parse<Bad>(0, nullptr); }
