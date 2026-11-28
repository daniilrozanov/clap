#include <clap/clap.h>

enum class Format {
    Text,
    Json
};
// clang-format off
struct Bad {
    [[=clap::long_arg("format"), =clap::long_arg("json", Format::Json)]]
    std::optional<Format> format;
    [[=clap::long_arg]] std::string json;
};
// clang-format on

auto probe() { return clap::parse<Bad>(0, nullptr); }
