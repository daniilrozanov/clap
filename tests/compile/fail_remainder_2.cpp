#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::remainder]] std::vector<int> tail;
};
// clang-format on

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
