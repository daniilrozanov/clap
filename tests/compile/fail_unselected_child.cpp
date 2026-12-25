#include <clap/clap.h>

#include <variant>
#include <vector>

struct Good {};
struct Bad {
    std::vector<bool> values;
    [[= clap::long_arg]] const char *value;
};
// clang-format off
struct Root { [[=clap::subcommand]] std::variant<Good, Bad> command; };
// clang-format on

auto probe() { return clap::parse<Root>(0, nullptr); }
