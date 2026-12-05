#include <clap/clap.h>

// clang-format off
struct [[=clap::command_name("Run")]] Upper {};
struct [[=clap::command_name("run")]] Lower {};
struct Root {
    [[=clap::long_arg("run")]] bool run;
    [[=clap::subcommand]] std::variant<Upper, Lower> command;
};
// clang-format on

auto probe() { return clap::parse<Root>(0, nullptr); }
