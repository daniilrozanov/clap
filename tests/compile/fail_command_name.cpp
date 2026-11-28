#include <clap/clap.h>

// clang-format off
struct [[=clap::command_name("not/a/command")]] Bad {};
// clang-format on

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
