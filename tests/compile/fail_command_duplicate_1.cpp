#include <clap/clap.h>

// clang-format off
struct [[=clap::command_name("run"), =clap::command_name("remove")]] Run {};
struct Remove {};
struct Root {
    [[=clap::subcommand]] std::variant<std::monostate, Run, Remove> command;
};
// clang-format on

auto probe() { return clap::parse<Root>(std::span<const std::string_view>{}); }
