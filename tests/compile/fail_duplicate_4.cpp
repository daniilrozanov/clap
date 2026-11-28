#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::long_arg]] std::string outputFile;
    [[=clap::long_arg]] std::vector<std::string> output_file;
};
// clang-format on

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
