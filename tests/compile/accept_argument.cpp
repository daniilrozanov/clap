#include <clap/detail/argument.h>
#include <clap/detail/schema.h>

#include <concepts>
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
static_assert([] consteval {
    constexpr clap::settings options{.negative_names = true};
    constexpr clap::detail::schema command{^^Args, options};
    const auto fields = command.fields();
    const auto counter_names = command.bindings(fields[0]);
    const auto color_names = command.bindings(fields[2]);
    return counter_names[0].action == clap::detail::binding_action::increment &&
           counter_names[1].action == clap::detail::binding_action::constant &&
           std::same_as<clap::detail::field_value<Args, command.fields()[1]>, int> &&
           color_names[1].name.view() == "no-color" && fields[3].required &&
           fields[4].kind == clap::detail::field_kind::remainder && command.help_bindings().size() == 2;
}());
