#include <clap/clap.h>

// clang-format off
enum class Choice {
    First [[=clap::enum_name("text"), =clap::enum_name("text")]],
};
// clang-format on
struct Args {
    Choice choice;
};

auto probe() { return clap::parse<Args>(std::span<const std::string_view>{}); }
