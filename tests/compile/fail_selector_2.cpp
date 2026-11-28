#include <clap/clap.h>

struct Child {};
// clang-format off
struct Bad {
    [[=clap::subcommand]] std::variant<Child, std::monostate> command;
};
// clang-format on

auto probe() { return clap::parse<Bad>(0, nullptr); }
