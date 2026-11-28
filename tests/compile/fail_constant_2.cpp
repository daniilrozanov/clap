#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::short_arg('p', 3.14)]] std::optional<float> precision;
};
// clang-format on

auto probe() { return clap::parse<Bad>(0, nullptr); }
