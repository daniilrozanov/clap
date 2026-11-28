#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::on_repeat(clap::repeat_policy::last_wins)]] int value;
};
// clang-format on

auto probe() { return clap::parse<Bad>(0, nullptr); }
