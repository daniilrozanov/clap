#include <clap/clap.h>

// clang-format off
struct [[=clap::command_name("run"), =clap::command_name("run")]] Run {};
struct Root {
    [[=clap::subcommand]] std::variant<Run> command;
};
// clang-format on

auto probe() { return clap::parse<Root>(std::span<const std::string_view>{}); }
