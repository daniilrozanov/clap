#include <clap/clap.h>

struct Run {};
// clang-format off
struct Root {
    [[=clap::subcommand]] std::variant<Run, Run> command;
};
// clang-format on

auto probe() { return clap::parse<Root>(std::span<const std::string_view>{}); }
