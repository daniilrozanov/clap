#include <catch2/catch_test_macros.hpp>

#include <clap/clap.h>

#include <array>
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
    using enum clap::detail::argument::Kind;
    using enum clap::detail::argument::Action;
    using enum clap::detail::argument::Requirement;
    using enum clap::detail::argument::Appearance;
    using vec_int = std::vector<int>;

    // clang-format off
    struct A {
        [[=clap::long_arg]] int a;
        [[=clap::short_arg]] int b;
        int c;
        std::vector<int> d;
        [[= clap::short_arg]] std::vector<int> e;
        vec<int> f;
        vec_int g;
        int h = 5;
        std::optional<int> i;
    };
    // clang-format on

    CHECK(argument_matches(^^A::a, Named, Value, Required, Single, std::nullopt));
    CHECK(argument_matches(^^A::b, Named, Value, Required, Single, 'b'));
    CHECK(argument_matches(^^A::c, Positional, None, Required, Single, std::nullopt));
    CHECK(argument_matches(^^A::d, Positional, None, Optional, Multiple, std::nullopt));
    CHECK(argument_matches(^^A::e, Named, Value, Optional, Multiple, 'e'));
    CHECK(argument_matches(^^A::f, Positional, None, Optional, Multiple, std::nullopt));
    CHECK(argument_matches(^^A::g, Positional, None, Optional, Multiple, std::nullopt));
    CHECK(argument_matches(^^A::h, Positional, None, Optional, Single, std::nullopt));
    CHECK(argument_matches(^^A::i, Positional, None, Optional, Single, std::nullopt));
}

TEST_CASE("argument reflects member types and receiver shapes", "[argument][metadata]") {
    using Integer = int;
    using MaybeInteger = std::optional<Integer>;
    using Integers = std::vector<Integer>;
    struct Fields {
        Integer scalar;
        MaybeInteger optional = 2;
        Integers collection;
        std::vector<bool> flags;
    };
    constexpr auto checks = [] consteval {
        using clap::detail::argument;
        using clap::detail::receiver_shape;
        const argument scalar(^^Fields::scalar);
        const argument optional(^^Fields::optional);
        const argument collection(^^Fields::collection);
        const argument flags(^^Fields::flags);
        return std::array{
            scalar.member == (^^Fields::scalar) &&
                scalar.arg_type == (^^int)&&scalar.shape == receiver_shape::scalar &&
                !scalar.has_initializer && scalar.kind == argument::Kind::Positional &&
                scalar.requirement == argument::Requirement::Required &&
                scalar.appearance == argument::Appearance::Single && scalar.names.empty() &&
                !scalar.is_count_annotated,
            optional.member == (^^Fields::optional) &&
                optional.arg_type == (^^int)&&optional.shape == receiver_shape::optional &&
                optional.has_initializer && optional.kind == argument::Kind::Positional &&
                optional.requirement == argument::Requirement::Optional &&
                optional.appearance == argument::Appearance::Single && optional.names.empty(),
            collection.member == (^^Fields::collection) &&
                collection.arg_type == (^^int)&&collection.shape == receiver_shape::collection &&
                !collection.has_initializer && collection.kind == argument::Kind::Positional &&
                collection.requirement == argument::Requirement::Optional &&
                collection.appearance == argument::Appearance::Multiple && collection.names.empty(),
            flags.member == (^^Fields::flags) &&
                flags.arg_type == (^^bool)&&flags.shape == receiver_shape::collection &&
                !flags.has_initializer && flags.kind == argument::Kind::Positional &&
                flags.requirement == argument::Requirement::Optional &&
                flags.appearance == argument::Appearance::Multiple && flags.names.empty(),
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
        using clap::detail::argument;
        using clap::detail::receiver_shape;
        using Action = argument::Action;
        const argument counter(^^Fields::verbosity);
        const argument format(^^Fields::format);
        const argument preset(^^Fields::preset);
        return std::array{
            counter.member == (^^Fields::verbosity) &&
                counter.arg_type == (^^unsigned)&&counter.shape == receiver_shape::scalar &&
                counter.has_initializer && counter.is_count_annotated &&
                counter.kind == argument::Kind::Named &&
                counter.requirement == argument::Requirement::Optional &&
                counter.appearance == argument::Appearance::Single && counter.names.size() == 3 &&
                counter.description.empty() && counter.value_name == "VERBOSITY",
            counter.names.size() == 3 && counter.names[0].is_short &&
                counter.names[0].name == "v" && counter.names[0].action == Action::Increment &&
                counter.names[0].constant == std::meta::info{} && !counter.names[0].generated &&
                !counter.names[1].is_short && counter.names[1].name == "debug" &&
                counter.names[1].action == Action::Constant &&
                std::meta::extract<int>(counter.names[1].constant) == 3 &&
                !counter.names[1].generated && !counter.names[2].is_short &&
                counter.names[2].name == "verbosity" &&
                counter.names[2].action == Action::Increment &&
                counter.names[2].constant == std::meta::info{} && !counter.names[2].generated,
            format.member == (^^Fields::format) && format.arg_type == (^^Format) &&
                format.shape == receiver_shape::optional && !format.has_initializer &&
                !format.is_count_annotated && format.kind == argument::Kind::Named &&
                format.requirement == argument::Requirement::Optional &&
                format.appearance == argument::Appearance::Single && format.names.size() == 3 &&
                format.description == "Output format" && format.value_name == "FORMAT",
            format.names.size() == 3 && !format.names[0].is_short &&
                format.names[0].name == "format" && format.names[0].action == Action::Value &&
                format.names[0].constant == std::meta::info{} && !format.names[0].generated &&
                format.names[1].is_short && format.names[1].name == "J" &&
                format.names[1].action == Action::Constant &&
                std::meta::extract<Format>(format.names[1].constant) == Format::Json &&
                !format.names[1].generated && !format.names[2].is_short &&
                format.names[2].name == "json" && format.names[2].action == Action::Constant &&
                std::meta::extract<Format>(format.names[2].constant) == Format::Json &&
                !format.names[2].generated,
            preset.arg_type == (^^Format) && !preset.has_initializer &&
                preset.kind == argument::Kind::Named &&
                preset.requirement == argument::Requirement::Required && preset.names.size() == 1 &&
                !preset.names[0].is_short && preset.names[0].name == "text" &&
                preset.names[0].action == Action::Constant &&
                std::meta::extract<Format>(preset.names[0].constant) == Format::Text &&
                !preset.names[0].generated,
        };
    }();
    CHECK(checks[0]);
    CHECK(checks[1]);
    CHECK(checks[2]);
    CHECK(checks[3]);
    CHECK(checks[4]);
}

TEST_CASE("argument generates inverse bindings after explicit Boolean aliases",
          "[argument][bindings]") {
    // clang-format off
    struct Fields {
        [[=clap::long_arg, =clap::short_arg('C', false),
          =clap::long_arg("colour", true), =clap::long_arg("disable", false),
          =clap::short_arg('c')]] std::optional<bool> color;
    };
    // clang-format on
    constexpr clap::settings options{.negative_names = true};
    constexpr auto checks = [] consteval {
        using clap::detail::argument;
        const argument field(^^Fields::color, options);
        if (field.names.size() != 7)
            return std::array{false, false, false};
        const auto matches = [](const argument::binding &name, bool short_name,
                                std::string_view spelling, bool value, bool generated) {
            return name.is_short == short_name && name.name == spelling &&
                   name.action == argument::Action::Constant &&
                   std::meta::extract<bool>(name.constant) == value && name.generated == generated;
        };
        return std::array{
            field.member == (^^Fields::color) &&
                field.arg_type == (^^bool)&&field.shape == clap::detail::receiver_shape::optional &&
                !field.has_initializer && !field.is_count_annotated &&
                field.kind == argument::Kind::Named &&
                field.requirement == argument::Requirement::Optional &&
                field.appearance == argument::Appearance::Single && field.negative_names,
            matches(field.names[0], false, "color", true, false) &&
                matches(field.names[1], true, "C", false, false) &&
                matches(field.names[2], false, "colour", true, false) &&
                matches(field.names[3], false, "disable", false, false) &&
                matches(field.names[4], true, "c", true, false),
            matches(field.names[5], false, "no-color", false, true) &&
                matches(field.names[6], false, "no-colour", false, true),
        };
    }();
    CHECK(checks[0]);
    CHECK(checks[1]);
    CHECK(checks[2]);
}

TEST_CASE("argument classifies selectors, raw tails and policies", "[argument][metadata]") {
    struct Child {};
    // clang-format off
    struct Fields {
        [[=clap::subcommand, =clap::value_name("COMMAND")]]
        std::variant<std::monostate, Child> optional;
        [[=clap::subcommand]] std::variant<Child> required;
        [[=clap::remainder, =clap::description("Raw input")]]
        std::vector<std::string> tail = {"default"};
        [[=clap::long_arg, =clap::on_repeat(clap::repeat_policy::last_wins)]] int outputFile;
        [[=clap::long_arg, =clap::negative_names(false)]] bool color;
    };
    // clang-format on
    constexpr clap::settings options{
        .on_repeat = clap::repeat_policy::error,
        .negative_names = true,
    };
    constexpr auto checks = [] consteval {
        using clap::detail::argument;
        using clap::detail::receiver_shape;
        const argument optional(^^Fields::optional, options);
        const argument required(^^Fields::required, options);
        const argument tail(^^Fields::tail, options);
        const argument output(^^Fields::outputFile, options);
        const argument color(^^Fields::color, options);
        return std::array{
            optional.member == (^^Fields::optional) &&
                optional.arg_type == (^^void)&&optional.shape == receiver_shape::variant &&
                !optional.has_initializer && optional.kind == argument::Kind::Selector &&
                optional.requirement == argument::Requirement::Optional &&
                optional.appearance == argument::Appearance::Single && optional.names.empty() &&
                optional.value_name == "COMMAND",
            required.member == (^^Fields::required) &&
                required.arg_type == (^^void)&&required.shape == receiver_shape::variant &&
                !required.has_initializer && required.kind == argument::Kind::Selector &&
                required.requirement == argument::Requirement::Required &&
                required.appearance == argument::Appearance::Single && required.names.empty() &&
                required.value_name == "REQUIRED",
            tail.member == (^^Fields::tail) && tail.arg_type == std::meta::dealias(^^std::string) &&
                tail.shape == receiver_shape::collection && tail.has_initializer &&
                tail.kind == argument::Kind::Remainder &&
                tail.requirement == argument::Requirement::Optional &&
                tail.appearance == argument::Appearance::Multiple && tail.names.empty() &&
                tail.description == "Raw input" && tail.value_name == "TAIL" &&
                tail.on_repeat == clap::repeat_policy::error && tail.negative_names,
            output.kind == argument::Kind::Named && output.value_name == "OUTPUT_FILE" &&
                output.description.empty() && output.on_repeat == clap::repeat_policy::last_wins &&
                output.negative_names,
            color.kind == argument::Kind::Named && !color.negative_names &&
                color.on_repeat == clap::repeat_policy::error && color.names.size() == 1 &&
                color.names[0].name == "color" && !color.names[0].generated,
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
    return accepts(^^NamedCounter<T>, [](const auto &) {
    });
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
    CHECK_FALSE(accepts(^^PositionalCount, [](const auto &) {
    }));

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
