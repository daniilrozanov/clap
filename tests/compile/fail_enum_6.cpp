#include <clap/clap.h>

// clang-format off
enum class Choice {
    SomeValue,
    some_value,
};
// clang-format on
struct Args {
    Choice choice;
};

auto probe() { return clap::parse<Args>(std::span<const std::string_view>{}); }
