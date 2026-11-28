#include <clap/clap.h>

struct Child {};
// clang-format off
struct Bad {
    std::optional<int> prefix;
    [[=clap::subcommand]] std::variant<std::monostate, Child> command;
};
// clang-format on

auto probe() { return clap::parse<Bad>(0, nullptr); }
