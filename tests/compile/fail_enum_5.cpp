#include <clap/clap.h>

// clang-format off
enum class Choice {
    First,
    Second [[=clap::enum_name("first")]],
};
// clang-format on
struct Args {
    Choice choice;
};

auto probe() { return clap::parse<Args>(0, nullptr); }
