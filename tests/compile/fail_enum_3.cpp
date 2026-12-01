#include <clap/clap.h>

// clang-format off
enum class Choice {
    First [[=clap::enum_name, =clap::enum_name("first")]],
};
// clang-format on
struct Args {
    Choice choice;
};

auto probe() { return clap::parse<Args>(0, nullptr); }
