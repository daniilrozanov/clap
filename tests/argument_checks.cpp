#include <catch2/catch_test_macros.hpp>

#include <clap/clap.h>

#include <array>
#include <concepts>
#include <filesystem>
#include <meta>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "test_checks.hpp"

template <typename T>
using vec = std::vector<T>;

TEST_CASE("argument annotation inference", "[argument][annotations]") {
    using enum clap::detail::field_kind;
    using enum clap::detail::binding_action;
    using enum clap::detail::receiver_shape;
    using vec_int = std::vector<int>;

    // clang-format off
    struct A {
        [[=clap::long_arg]] int a;
        [[=clap::short_arg]] int b;
        int c;
        [[= clap::short_arg]] std::vector<int> e;
        int h = 5;
        std::optional<int> i;
    };
    struct D { std::vector<int> d; };
    struct F { vec<int> f; };
    struct G { vec_int g; };
    struct digits {
        [[=clap::short_arg('1')]] bool flag;
        [[=clap::short_arg('9')]] std::optional<int> limit;
        [[=clap::short_arg('0')]] std::vector<std::string> values;
    };
    struct punctuation {
        [[=clap::short_arg('#')]] bool flag;
        [[=clap::short_arg('@')]] std::optional<int> limit;
        [[=clap::short_arg(',')]] std::vector<std::string> values;
        [[=clap::short_arg('_')]] int _value;
    };
    struct Paths {
        std::filesystem::path input;
        [[=clap::long_arg]] std::optional<std::filesystem::path> output;
        [[=clap::short_arg('I')]] std::vector<std::filesystem::path> include;
    };
    // clang-format on

    CHECK(argument_matches(^^A::a, named, value, true, scalar, std::nullopt));
    CHECK(argument_matches(^^A::b, named, value, true, scalar, 'b'));
    CHECK(argument_matches(^^A::c, positional, std::nullopt, true, scalar, std::nullopt));
    CHECK(argument_matches(^^D::d, positional, std::nullopt, false, collection, std::nullopt));
    CHECK(argument_matches(^^A::e, named, value, false, collection, 'e'));
    CHECK(argument_matches(^^F::f, positional, std::nullopt, false, collection, std::nullopt));
    CHECK(argument_matches(^^G::g, positional, std::nullopt, false, collection, std::nullopt));
    CHECK(argument_matches(^^A::h, positional, std::nullopt, false, scalar, std::nullopt));
    CHECK(argument_matches(^^A::i, positional, std::nullopt, false, optional, std::nullopt));
    CHECK(argument_matches(^^Paths::input, positional, std::nullopt, true, scalar, std::nullopt));
    CHECK(argument_matches(^^Paths::output, named, value, false, optional, std::nullopt));
    CHECK(argument_matches(^^Paths::include, named, value, false, collection, 'I'));
    CHECK(argument_matches(^^digits::flag, named, set_true, false, scalar, '1'));
    CHECK(argument_matches(^^digits::limit, named, value, false, optional, '9'));
    CHECK(argument_matches(^^digits::values, named, value, false, collection, '0'));
    CHECK(argument_matches(^^punctuation::flag, named, set_true, false, scalar, '#'));
    CHECK(argument_matches(^^punctuation::limit, named, value, false, optional, '@'));
    CHECK(argument_matches(^^punctuation::values, named, value, false, collection, ','));
    CHECK(argument_matches(^^punctuation::_value, named, value, true, scalar, '_'));
}

TEST_CASE("argument reflects member types and receiver shapes", "[argument][metadata]") {
    using Integer = int;
    using MaybeInteger = std::optional<Integer>;
    using Integers = std::vector<Integer>;
    struct Fields {
        Integer scalar;
        MaybeInteger optional = 2;
        Integers collection;
    };
    struct Flags {
        std::vector<bool> flags;
    };
    constexpr auto checks = [] consteval {
        using clap::detail::field_kind;
        using clap::detail::receiver_shape;
        constexpr clap::detail::schema command{^^Fields};
        constexpr clap::detail::schema boolean_command{^^Flags};
        const auto &scalar = command.fields()[0];
        const auto &optional = command.fields()[1];
        const auto &collection = command.fields()[2];
        const auto &flags = boolean_command.fields()[0];
        return std::array{
            clap::detail::field_member<Fields, command.fields()[0]>() == (^^Fields::scalar) &&
                std::same_as<clap::detail::field_value<Fields, command.fields()[0]>, int> &&
                scalar.shape == receiver_shape::scalar && scalar.kind == field_kind::positional && scalar.required &&
                !scalar.multiple() && command.bindings(scalar).empty(),
            clap::detail::field_member<Fields, command.fields()[1]>() == (^^Fields::optional) &&
                std::same_as<clap::detail::field_value<Fields, command.fields()[1]>, int> &&
                optional.shape == receiver_shape::optional && optional.kind == field_kind::positional &&
                !optional.required && !optional.multiple() && command.bindings(optional).empty(),
            clap::detail::field_member<Fields, command.fields()[2]>() == (^^Fields::collection) &&
                std::same_as<clap::detail::field_value<Fields, command.fields()[2]>, int> &&
                collection.shape == receiver_shape::collection && collection.kind == field_kind::positional &&
                !collection.required && collection.multiple() && command.bindings(collection).empty(),
            clap::detail::field_member<Flags, boolean_command.fields()[0]>() == (^^Flags::flags) &&
                std::same_as<clap::detail::field_value<Flags, boolean_command.fields()[0]>, bool> &&
                flags.shape == receiver_shape::collection && flags.kind == field_kind::positional && !flags.required &&
                flags.multiple() && boolean_command.bindings(flags).empty(),
        };
    }();
    CHECK(checks[0]);
    CHECK(checks[1]);
    CHECK(checks[2]);
    CHECK(checks[3]);
}

TEST_CASE("argument preserves counter and enum alias actions", "[argument][bindings]") {
    enum class Format {
        Text,
        Json
    };
    // clang-format off
    struct Fields {
        [[=clap::short_arg('v'), =clap::long_arg("debug", 3),
          =clap::long_arg, =clap::count]] unsigned verbosity = 9;
        [[=clap::long_arg, =clap::short_arg('J', Format::Json),
          =clap::long_arg("json", Format::Json), =clap::value_name("FORMAT"),
          =clap::description("Output format")]] std::optional<Format> format;
        [[=clap::long_arg("text", Format::Text)]] Format preset;
    };
    // clang-format on
    constexpr auto checks = [] consteval {
        using clap::detail::field_kind;
        using clap::detail::receiver_shape;
        using Action = clap::detail::binding_action;
        constexpr clap::detail::schema command{^^Fields};
        const auto &counter = command.fields()[0];
        const auto &format = command.fields()[1];
        const auto &preset = command.fields()[2];
        const auto counter_names = command.bindings(counter);
        const auto format_names = command.bindings(format);
        const auto preset_names = command.bindings(preset);
        return std::array{
            clap::detail::field_member<Fields, command.fields()[0]>() == (^^Fields::verbosity) &&
                std::same_as<clap::detail::field_value<Fields, command.fields()[0]>, unsigned> &&
                counter.shape == receiver_shape::scalar && counter.kind == field_kind::counter && counter.named() &&
                !counter.required && !counter.multiple() && counter_names.size() == 3 &&
                counter.description.view().empty() && counter.value_name.view() == "VERBOSITY",
            counter_names.size() == 3 && counter_names[0].is_short && counter_names[0].name.view() == "v" &&
                counter_names[0].action == Action::increment && !counter_names[1].is_short &&
                counter_names[1].name.view() == "debug" && counter_names[1].action == Action::constant &&
                std::meta::extract<int>(clap::detail::binding_constant(^^Fields::verbosity, counter_names[1])) == 3 &&
                !counter_names[2].is_short && counter_names[2].name.view() == "verbosity" &&
                counter_names[2].action == Action::increment,
            clap::detail::field_member<Fields, command.fields()[1]>() == (^^Fields::format) &&
                std::same_as<clap::detail::field_value<Fields, command.fields()[1]>, Format> &&
                format.shape == receiver_shape::optional && format.kind == field_kind::named && !format.required &&
                !format.multiple() && format_names.size() == 3 && format.description.view() == "Output format" &&
                format.value_name.view() == "FORMAT",
            format_names.size() == 3 && !format_names[0].is_short && format_names[0].name.view() == "format" &&
                format_names[0].action == Action::value && format_names[1].is_short &&
                format_names[1].name.view() == "J" && format_names[1].action == Action::constant &&
                std::meta::extract<Format>(clap::detail::binding_constant(^^Fields::format, format_names[1])) ==
                    Format::Json &&
                !format_names[2].is_short && format_names[2].name.view() == "json" &&
                format_names[2].action == Action::constant &&
                std::meta::extract<Format>(clap::detail::binding_constant(^^Fields::format, format_names[2])) ==
                    Format::Json,
            std::same_as<clap::detail::field_value<Fields, command.fields()[2]>, Format> &&
                preset.kind == field_kind::named && preset.required && preset_names.size() == 1 &&
                !preset_names[0].is_short && preset_names[0].name.view() == "text" &&
                preset_names[0].action == Action::constant &&
                std::meta::extract<Format>(clap::detail::binding_constant(^^Fields::preset, preset_names[0])) ==
                    Format::Text,
        };
    }();
    CHECK(checks[0]);
    CHECK(checks[1]);
    CHECK(checks[2]);
    CHECK(checks[3]);
    CHECK(checks[4]);
}

TEST_CASE("argument generates inverse bindings after explicit Boolean aliases", "[argument][bindings]") {
    // clang-format off
    struct Fields {
        [[=clap::long_arg, =clap::short_arg('C', false),
          =clap::long_arg("colour", true), =clap::long_arg("disable", false),
          =clap::short_arg('c')]] std::optional<bool> color;
    };
    // clang-format on
    constexpr clap::settings options{.negative_names = true};
    constexpr auto checks = [] consteval {
        constexpr clap::detail::schema command{^^Fields, options};
        const auto &field = command.fields()[0];
        const auto names = command.bindings(field);
        if (names.size() != 7)
            return std::array{false, false, false};
        const auto matches = [](const clap::detail::binding_record &name, bool short_name, std::string_view spelling,
                                bool value) consteval {
            return name.is_short == short_name && name.name.view() == spelling &&
                   std::meta::extract<bool>(clap::detail::binding_constant(^^Fields::color, name)) == value;
        };
        return std::array{
            clap::detail::field_member<Fields, command.fields()[0]>() == (^^Fields::color) &&
                std::same_as<clap::detail::field_value<Fields, command.fields()[0]>, bool> &&
                field.shape == clap::detail::receiver_shape::optional &&
                field.kind == clap::detail::field_kind::named && !field.required && !field.multiple(),
            matches(names[0], false, "color", true) && matches(names[1], true, "C", false) &&
                matches(names[2], false, "colour", true) && matches(names[3], false, "disable", false) &&
                matches(names[4], true, "c", true),
            matches(names[5], false, "no-color", false) && matches(names[6], false, "no-colour", false),
        };
    }();
    CHECK(checks[0]);
    CHECK(checks[1]);
    CHECK(checks[2]);
}

TEST_CASE("argument classifies selectors, raw tails and policies", "[argument][metadata]") {
    struct Child {};
    // clang-format off
    struct OptionalSelector {
        [[=clap::subcommand, =clap::value_name("COMMAND")]]
        std::variant<std::monostate, Child> optional;
    };
    struct RequiredSelector {
        [[=clap::subcommand]] std::variant<Child> required;
    };
    struct RawTail {
        [[=clap::remainder, =clap::description("Raw input")]]
        std::vector<std::string> tail = {"default"};
    };
    struct Fields {
        [[=clap::long_arg, =clap::on_repeat(clap::repeat_policy::last_wins)]] int outputFile;
        [[=clap::long_arg, =clap::negative_names(false)]] bool color;
    };
    // clang-format on
    constexpr clap::settings options{
        .on_repeat = clap::repeat_policy::error,
        .negative_names = true,
    };
    constexpr auto checks = [] consteval {
        using clap::detail::field_kind;
        using clap::detail::receiver_shape;
        constexpr clap::detail::schema optional_command{^^OptionalSelector, options};
        constexpr clap::detail::schema required_command{^^RequiredSelector, options};
        constexpr clap::detail::schema raw_command{^^RawTail, options};
        const clap::detail::schema command{^^Fields, options};
        const auto &optional = optional_command.fields()[0];
        const auto &required = required_command.fields()[0];
        const auto &tail = raw_command.fields()[0];
        const auto &output = command.fields()[0];
        const auto &color = command.fields()[1];
        const auto color_names = command.bindings(color);
        return std::array{
            clap::detail::field_member<OptionalSelector, optional_command.fields()[0]>() ==
                    (^^OptionalSelector::optional) &&
                std::same_as<clap::detail::field_value<OptionalSelector, optional_command.fields()[0]>, void> &&
                optional.shape == receiver_shape::variant && optional.kind == field_kind::selector &&
                !optional.required && !optional.multiple() && optional_command.bindings(optional).empty() &&
                optional.value_name.view() == "COMMAND",
            clap::detail::field_member<RequiredSelector, required_command.fields()[0]>() ==
                    (^^RequiredSelector::required) &&
                std::same_as<clap::detail::field_value<RequiredSelector, required_command.fields()[0]>, void> &&
                required.shape == receiver_shape::variant && required.kind == field_kind::selector &&
                required.required && !required.multiple() && required_command.bindings(required).empty() &&
                required.value_name.view() == "REQUIRED",
            clap::detail::field_member<RawTail, raw_command.fields()[0]>() == (^^RawTail::tail) &&
                std::same_as<clap::detail::field_value<RawTail, raw_command.fields()[0]>, std::string> &&
                tail.shape == receiver_shape::collection && tail.kind == field_kind::remainder && !tail.required &&
                tail.multiple() && raw_command.bindings(tail).empty() && tail.description.view() == "Raw input" &&
                tail.value_name.view() == "TAIL" && tail.on_repeat == clap::repeat_policy::last_wins,
            output.kind == field_kind::named && output.value_name.view() == "OUTPUT_FILE" &&
                output.description.view().empty() && output.on_repeat == clap::repeat_policy::last_wins,
            color.kind == field_kind::named && color.on_repeat == clap::repeat_policy::error &&
                color_names.size() == 1 && color_names[0].name.view() == "color",
        };
    }();
    CHECK(checks[0]);
    CHECK(checks[1]);
    CHECK(checks[2]);
    CHECK(checks[3]);
    CHECK(checks[4]);
}

// clang-format off
template <typename T>
struct NamedCounter {
    [[=clap::long_arg, =clap::count]] T value;
};
// clang-format on

template <typename T>
consteval bool accepts_counter() {
    return accepts(^^NamedCounter<T>);
}

TEST_CASE("countable type currently follows integral", "[argument][count]") {
    CHECK(clap::countable_type<int>);
    CHECK(clap::countable_type<unsigned long long>);
    CHECK(clap::countable_type<bool>);
    CHECK(clap::countable_type<char>);
    CHECK_FALSE(clap::countable_type<float>);
    CHECK_FALSE(clap::countable_type<std::string>);
    CHECK_FALSE(clap::countable_type<std::optional<int>>);
}

TEST_CASE("count annotation validation", "[validation][count]") {
    // clang-format off
    struct PositionalCount {
        [[=clap::count]] int value;
    };
    // clang-format on
    CHECK_FALSE(accepts(^^PositionalCount));

    CHECK(accepts_counter<short>());
    CHECK(accepts_counter<unsigned short>());
    CHECK(accepts_counter<int>());
    CHECK(accepts_counter<unsigned>());
    CHECK(accepts_counter<long>());
    CHECK(accepts_counter<unsigned long>());
    CHECK(accepts_counter<long long>());
    CHECK(accepts_counter<unsigned long long>());

    CHECK_FALSE(accepts_counter<bool>());
    CHECK_FALSE(accepts_counter<char>());
    CHECK_FALSE(accepts_counter<signed char>());
    CHECK_FALSE(accepts_counter<unsigned char>());
    CHECK_FALSE(accepts_counter<wchar_t>());
    CHECK_FALSE(accepts_counter<char8_t>());
    CHECK_FALSE(accepts_counter<char16_t>());
    CHECK_FALSE(accepts_counter<char32_t>());
    CHECK_FALSE(accepts_counter<float>());
    CHECK_FALSE(accepts_counter<double>());
    CHECK_FALSE(accepts_counter<long double>());
    CHECK_FALSE(accepts_counter<std::string>());
    CHECK_FALSE(accepts_counter<std::optional<unsigned>>());
    CHECK_FALSE(accepts_counter<std::optional<bool>>());
    CHECK_FALSE(accepts_counter<std::vector<int>>());
    CHECK_FALSE(accepts_counter<std::vector<bool>>());

    enum class IntegerEnum : unsigned {
    };
    struct IntegerLike {
        explicit IntegerLike(int) {}
        IntegerLike &operator++() { return *this; }
    };
    CHECK_FALSE(accepts_counter<IntegerEnum>());
    CHECK_FALSE(accepts_counter<IntegerLike>());
}
