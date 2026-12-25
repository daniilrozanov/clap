#include <clap/clap.h>

// clang-format off
enum class Choice {
    SomeValue,
    AnotherValue [[=clap::enum_name("some-value")]],
};
// clang-format on
struct Args {
    Choice choice;
};

auto probe() { return clap::parse<Args>(0, nullptr); }
