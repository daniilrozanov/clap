#include <clap/clap.h>

struct Good {};
struct Bad {
    std::vector<std::optional<int>> values;
};
// clang-format off
struct Branch {
    [[=clap::subcommand]] std::variant<std::monostate, Good, Bad> command;
};
struct Root {
    [[=clap::subcommand]] std::variant<std::monostate, Branch> command;
};
// clang-format on

auto probe() { return clap::parse<Root>(std::span<const std::string_view>{}); }
