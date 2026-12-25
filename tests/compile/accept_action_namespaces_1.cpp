#include <clap/clap.h>

enum class Format {
    Text,
    Json
};
// clang-format off
struct Args {
    [[=clap::short_arg('v'), =clap::long_arg("d", 3), =clap::short_arg('D', 3),
      =clap::long_arg("Debug", 3), =clap::count]] unsigned verbosity;
    [[=clap::long_arg("j", Format::Json), =clap::short_arg('J', Format::Json)]]
    std::optional<Format> format;
    [[=clap::short_arg('d')]] std::string debug_file;
    [[=clap::long_arg("D")]] int depth;
    [[=clap::short_arg('j')]] std::string json_file;
    [[=clap::long_arg("J")]] int jobs;
    [[=clap::long_arg("debug")]] bool debug;
};
// clang-format on

auto probe() { return clap::parse<Args>(0, nullptr); }
