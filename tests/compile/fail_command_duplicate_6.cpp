#include <clap/clap.h>

struct Run {};
using RunAlias = Run;
// clang-format off
struct Root {
    [[=clap::subcommand]] std::variant<std::monostate, Run, RunAlias> command;
};
// clang-format on

auto probe() { return clap::parse<Root>(0, nullptr); }
