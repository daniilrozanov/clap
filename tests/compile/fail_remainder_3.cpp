#include <clap/clap.h>

// clang-format off
struct Bad {
    std::vector<std::string> files;
    [[=clap::remainder]] std::vector<std::string> tail;
};
// clang-format on

auto probe() { return clap::parse<Bad>(0, nullptr); }
