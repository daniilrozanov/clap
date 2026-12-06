#include <clap/detail/argument.h>

#include <optional>
#include <string>
#include <vector>

// clang-format off
struct Args {
    [[=clap::short_arg('v'), =clap::long_arg("quiet", 0), =clap::count]]
    unsigned verbosity = 4;
    [[=clap::long_arg, =clap::short_arg('n', 3)]]
    std::optional<int> number;
    [[=clap::long_arg]]
    bool color;
    std::string input;
    [[=clap::remainder]]
    std::vector<std::string> tail;
};
// clang-format on

static_assert(clap::countable_type<unsigned>);
static_assert(clap::text_character<char>);
static_assert(clap::detail::constant_compatible<unsigned, 0>);
static_assert(!clap::detail::constant_compatible<unsigned, -1>);
static_assert([] consteval {
    constexpr clap::settings options{.negative_names = true};
    using Argument = clap::detail::argument;
    const Argument counter(^^Args::verbosity, options);
    const Argument number(^^Args::number, options);
    const Argument color(^^Args::color, options);
    const Argument input(^^Args::input, options);
    const Argument tail(^^Args::tail, options);
    const std::vector<Argument> fields{counter, number, color, input, tail};
    clap::detail::validate_short_names(fields);
    clap::detail::validate_long_names(fields);
    clap::detail::validate_positional_multiargs(fields);
    clap::detail::validate_optional_positional_args(fields);
    std::vector<Argument::binding> builtins;
    clap::detail::validate_builtin_names(options.help_names, options.help, builtins);
    return counter.names[0].action == Argument::Action::Increment &&
           counter.names[1].action == Argument::Action::Constant &&
           (number.arg_type == ^^int)&&color.names[1].name == "no-color" &&
           input.requirement == Argument::Requirement::Required && tail.kind == Argument::Kind::Remainder &&
           builtins.size() == 2;
}());
