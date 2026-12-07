#include <clap/clap.h>

enum class Format {
    Text,
    Json
};
// clang-format off
struct Args {
    [[=clap::short_arg('v'), =clap::long_arg("d", 3), =clap::short_arg('D', 3),
      =clap::long_arg("Debug", 3), =clap::count]] unsigned verbosity;
    [[=clap::long_arg("j", Format::Json), =clap::short_arg('J', Format::Json)]]
    std::optional<Format> format;
    [[=clap::short_arg('d')]] std::string debug_file;
    [[=clap::long_arg("D")]] int depth;
    [[=clap::short_arg('j')]] std::string json_file;
    [[=clap::long_arg("J")]] int jobs;
    [[=clap::long_arg("debug")]] bool debug;
};
// clang-format on

static_assert([] consteval {
    const clap::detail::schema command{^^Args};
    const auto counter = command.bindings(command.fields()[0]);
    const auto format = command.bindings(command.fields()[1]);
    return counter[0].action == clap::detail::binding_action::increment &&
           counter[1].action == clap::detail::binding_action::constant &&
           counter[2].action == clap::detail::binding_action::constant &&
           format[0].action == clap::detail::binding_action::constant &&
           format[1].action == clap::detail::binding_action::constant;
}());

auto probe() { return clap::parse<Args>(0, nullptr); }
