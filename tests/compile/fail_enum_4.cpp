#include <clap/clap.h>

// clang-format off
enum class Choice {
    First [[=clap::enum_name("same")]] = 1,
    Second [[=clap::enum_name("same")]] = 1,
};
// clang-format on
struct Args {
    Choice choice;
};

auto probe() { return clap::parse<Args>(std::span<const std::string_view>{}); }
