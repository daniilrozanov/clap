#include <clap/clap.h>

struct Good {};
struct Bad {
    std::string_view value;
};
// clang-format off
struct Root { [[=clap::subcommand]] std::variant<Good, Bad> command; };
// clang-format on

auto probe() { return clap::parse<Root>(0, nullptr); }
