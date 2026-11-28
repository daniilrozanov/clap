#include <clap/clap.h>

struct Child {};
struct Other {};
// clang-format off
struct Bad {
    [[=clap::subcommand]] std::variant<Child> first;
    [[=clap::subcommand]] std::variant<Other> second;
};
// clang-format on

auto probe() { return clap::parse<Bad>(0, nullptr); }
