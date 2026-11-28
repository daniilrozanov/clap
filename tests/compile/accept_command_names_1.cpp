#include <clap/clap.h>

// clang-format off
namespace first {
struct Run {
    [[=clap::short_arg('v'), =clap::long_arg("verbose")]] std::vector<int> values;
};
}
namespace second {
struct Run {
    [[=clap::short_arg('v'), =clap::long_arg("verbose")]] bool enabled;
};
}
struct First {
    [[=clap::short_arg('v'), =clap::long_arg("verbose")]] std::optional<int> value;
    [[=clap::subcommand]] std::variant<std::monostate, first::Run> command;
};
struct Second {
    [[=clap::subcommand]] std::variant<std::monostate, second::Run> command;
};
struct Root {
    [[=clap::short_arg('v'), =clap::long_arg("verbose"), =clap::count]] unsigned verbosity;
    [[=clap::subcommand]] std::variant<std::monostate, First, Second> command;
};
// clang-format on

auto probe() { return clap::parse<Root>(0, nullptr); }
