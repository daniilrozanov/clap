#include <clap/clap.h>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>
#include <limits>
#include <set>

#include "test_checks.hpp"

namespace custom_schema {
struct value {
    int data;
    const int *begin() const { return &data; }
    const int *end() const { return &data + 1; }
};

struct constructed {
    constructed() = default;
    explicit constructed(std::string_view);
};

struct unassignable {
    int data;
    unassignable &operator=(const unassignable &) = delete;
};
} // namespace custom_schema

template <>
struct clap::scanner<custom_schema::value> {
    static std::expected<custom_schema::value, clap::scan_error> scan(std::string_view) noexcept;
};

template <>
struct clap::scanner<custom_schema::unassignable> {
    static std::expected<custom_schema::unassignable, clap::scan_error> scan(std::string_view) noexcept;
};

namespace {

template <typename T, clap::settings Settings = clap::settings{}>
consteval bool schema_accepts() {
    try {
        clap::detail::validate_schema(^^T, Settings);
        return true;
    } catch (const std::meta::exception &) {
        return false;
    }
}

enum class Format {
    Text,
    Json[[ = clap::enum_name, = clap::enum_name("application/json") ]],
    Yaml[[= clap::description("YAML output.")]]
};

// clang-format off
struct Mixed {
    [[=clap::short_arg('f'), =clap::long_arg,
      =clap::long_arg("json", Format::Json),
      =clap::description("Output format."), =clap::value_name("FORMAT")]]
    std::optional<Format> format;
};

struct Flags {
    [[=clap::long_arg, =clap::long_arg("colour"),
      =clap::short_arg('C', false), =clap::negative_names(true)]]
    std::optional<bool> color;
};

template <typename T, auto Constant>
struct ConstantField {
    [[=clap::long_arg("constant", Constant)]] T value;
};

template <typename T>
struct PositionalField { T value; };

template <typename T>
struct NamedField { [[=clap::long_arg]] T value; };

struct Labels {
    std::string outputFile;
    [[=clap::long_arg("fast", 3)]] unsigned speed;
};
// clang-format on

struct IgnoredMembers {
    static int method() { return 1; }
    static constexpr int constant = 42;
    using Type = int;
    struct Nested {
        std::string_view not_an_argument;
    };
    int value;
};

} // namespace

TEST_CASE("aliases retain individual actions and optional element types", "[schema][metadata]") {
    constexpr bool correct = [] consteval {
        const clap::detail::argument field(^^Mixed::format);
        using Action = clap::detail::argument::Action;
        return (field.arg_type == ^^Format) && field.names.size() == 3 && field.names[0].action == Action::Value &&
               field.names[1].action == Action::Value && field.names[2].action == Action::Constant &&
               std::meta::extract<Format>(field.names[2].constant) == Format::Json &&
               field.description == "Output format." && field.value_name == "FORMAT";
    }();
    CHECK(correct);
    CHECK(schema_accepts<Mixed>());
    CHECK(schema_accepts<Flags>());
    constexpr bool labels = [] consteval {
        const clap::detail::argument output(^^Labels::outputFile);
        const clap::detail::argument speed(^^Labels::speed);
        return output.value_name == "OUTPUT_FILE" && speed.requirement == clap::detail::argument::Requirement::Required;
    }();
    CHECK(labels);
}

TEST_CASE("constant compatibility is checked without textual conversion", "[schema][constant]") {
    CHECK(schema_accepts<ConstantField<unsigned, 0>>());
    CHECK_FALSE(schema_accepts<ConstantField<unsigned, -1>>());
    CHECK_FALSE(schema_accepts<ConstantField<int, 1.5>>());
    CHECK(schema_accepts<ConstantField<int, 1.0>>());
    CHECK(schema_accepts<ConstantField<double, 3>>());
    CHECK_FALSE(schema_accepts<ConstantField<float, 3.14>>());
    CHECK(schema_accepts<ConstantField<float, 3.14f>>());
    CHECK(schema_accepts<ConstantField<bool, false>>());
    CHECK_FALSE(schema_accepts<ConstantField<bool, 0>>());
    CHECK(schema_accepts<ConstantField<Format, Format::Json>>());
    CHECK_FALSE(schema_accepts<ConstantField<Format, 1>>());
    CHECK_FALSE(schema_accepts<ConstantField<std::vector<int>, 1>>());
    CHECK(schema_accepts<ConstantField<signed char, -128>>());
    CHECK_FALSE(schema_accepts<ConstantField<signed char, -129>>());
    CHECK(schema_accepts<ConstantField<unsigned char, 255>>());
    CHECK_FALSE(schema_accepts<ConstantField<unsigned char, 256>>());
    CHECK(schema_accepts<ConstantField<double, 9007199254740992ULL>>());
    CHECK_FALSE(schema_accepts<ConstantField<double, 9007199254740993ULL>>());
    CHECK_FALSE(schema_accepts<ConstantField<long long, 9223372036854775808.0>>());
    CHECK(schema_accepts<ConstantField<long long, -9223372036854775808.0>>());
    CHECK_FALSE(schema_accepts<ConstantField<unsigned long long, 18446744073709551616.0>>());
    CHECK_FALSE(schema_accepts<ConstantField<unsigned, -0.5>>());
    CHECK_FALSE(schema_accepts<ConstantField<float, std::numeric_limits<double>::max()>>());
}

TEST_CASE("annotation multiplicity and applicability are declaration errors", "[schema]") {
    // clang-format off
    struct Duplicate { [[=clap::long_arg, =clap::count, =clap::count]] int value; };
    struct WrongRepeat {
        [[=clap::long_arg, =clap::on_repeat(clap::repeat_policy::error)]]
        std::vector<int> value;
    };
    struct WrongNegative { [[=clap::long_arg, =clap::negative_names(true)]] int value; };
    struct WrongLabel { [[=clap::long_arg, =clap::value_name("BOOL")]] bool value; };
    struct ConstantLabel {
        [[=clap::long_arg("fast", 3), =clap::value_name("SPEED")]] unsigned value;
    };
    struct WrongTarget { [[=clap::command_name("value")]] int value; };
    struct Unsupported { std::string_view value; };
    struct Nested { std::optional<std::vector<int>> value; };
    // clang-format on
    CHECK_FALSE(schema_accepts<Duplicate>());
    CHECK_FALSE(schema_accepts<WrongRepeat>());
    CHECK_FALSE(schema_accepts<WrongNegative>());
    CHECK_FALSE(schema_accepts<WrongLabel>());
    CHECK_FALSE(schema_accepts<ConstantLabel>());
    CHECK_FALSE(schema_accepts<WrongTarget>());
    CHECK_FALSE(schema_accepts<Unsupported>());
    CHECK_FALSE(schema_accepts<Nested>());
}

TEST_CASE("all singleton annotations reject repetition on their valid targets", "[schema]") {
    // clang-format off
    struct Description {
        [[=clap::description("same"), =clap::description("same")]] int value;
    };
    struct Label { [[=clap::value_name("V"), =clap::value_name("V")]] int value; };
    struct Repeat {
        [[=clap::long_arg, =clap::on_repeat(clap::repeat_policy::error),
          =clap::on_repeat(clap::repeat_policy::error)]] int value;
    };
    struct Negative {
        [[=clap::long_arg, =clap::negative_names(false), =clap::negative_names(false)]] bool value;
    };
    struct Raw { [[=clap::remainder, =clap::remainder]] std::vector<std::string> value; };
    struct Child {};
    struct Selector {
        [[=clap::subcommand, =clap::subcommand]] std::variant<Child> command;
    };
    struct WrongMethod { [[=clap::count]] void method() {} };
    struct WrongNested { struct [[=clap::long_arg]] Nested {}; };
    struct BareFactory { [[=clap::description]] int value; };
    // clang-format on
    CHECK_FALSE(schema_accepts<Description>());
    CHECK_FALSE(schema_accepts<Label>());
    CHECK_FALSE(schema_accepts<Repeat>());
    CHECK_FALSE(schema_accepts<Negative>());
    CHECK_FALSE(schema_accepts<Raw>());
    CHECK_FALSE(schema_accepts<Selector>());
    CHECK_FALSE(schema_accepts<WrongMethod>());
    CHECK_FALSE(schema_accepts<WrongNested>());
    CHECK_FALSE(schema_accepts<BareFactory>());
}

TEST_CASE("built-in and generated names participate in collision checks", "[schema][names]") {
    // clang-format off
    struct Help { [[=clap::long_arg]] bool help; };
    struct Collision {
        [[=clap::long_arg, =clap::negative_names(true)]] bool color;
        [[=clap::long_arg("no-color")]] bool other;
    };
    struct SameField { [[=clap::long_arg, =clap::long_arg("value")]] int value; };
    // clang-format on
    CHECK_FALSE(schema_accepts<Help>());
    CHECK(schema_accepts<Help, clap::settings{.help = false}>());
    CHECK_FALSE(schema_accepts<Collision>());
    CHECK_FALSE(schema_accepts<SameField>());
    CHECK_FALSE(schema_accepts<Flags, clap::settings{.help_names = {clap::long_arg("no-color")}}>());
}

TEST_CASE("command trees validate unselected alternatives and selectors", "[schema][commands]") {
    // clang-format off
    struct [[=clap::command_name, =clap::command_name("a")]] Add { std::string file; };
    struct List { [[=clap::long_arg]] bool all; };
    struct Root { [[=clap::subcommand]] std::variant<std::monostate, Add, List> command; };
    struct InvalidChild { std::vector<bool> values; [[=clap::long_arg]] std::string_view bad; };
    struct InvalidTree { [[=clap::subcommand]] std::variant<Add, InvalidChild> command; };
    struct InitializedSelector {
        [[=clap::subcommand]] std::variant<Add, List> command = Add{};
    };
    struct OptionalPrefix {
        std::optional<int> prefix;
        [[=clap::subcommand]] std::variant<Add, List> command;
    };
    // clang-format on
    CHECK(schema_accepts<Root>());
    CHECK_FALSE(schema_accepts<InvalidTree>());
    CHECK_FALSE(schema_accepts<InitializedSelector>());
    CHECK_FALSE(schema_accepts<OptionalPrefix>());
}

TEST_CASE("supported receiver forms are classified by type rather than range", "[schema][types]") {
    CHECK(schema_accepts<PositionalField<custom_schema::value>>());
    CHECK(schema_accepts<NamedField<custom_schema::value>>());
    CHECK(schema_accepts<NamedField<std::optional<custom_schema::value>>>());
    CHECK(schema_accepts<NamedField<std::vector<custom_schema::value>>>());
    CHECK_FALSE(schema_accepts<NamedField<custom_schema::constructed>>());
    CHECK_FALSE(schema_accepts<NamedField<custom_schema::unassignable>>());
    CHECK_FALSE(schema_accepts<NamedField<std::optional<custom_schema::unassignable>>>());
    CHECK(schema_accepts<NamedField<std::vector<custom_schema::unassignable>>>());
    constexpr auto shape = clap::detail::argument(^^NamedField<custom_schema::value>::value).shape;
    CHECK(shape == clap::detail::receiver_shape::scalar);
    CHECK(schema_accepts<PositionalField<short>>());
    CHECK(schema_accepts<PositionalField<unsigned short>>());
    CHECK(schema_accepts<PositionalField<int>>());
    CHECK(schema_accepts<PositionalField<unsigned>>());
    CHECK(schema_accepts<PositionalField<long>>());
    CHECK(schema_accepts<PositionalField<unsigned long>>());
    CHECK(schema_accepts<PositionalField<long long>>());
    CHECK(schema_accepts<PositionalField<unsigned long long>>());
    CHECK(schema_accepts<PositionalField<signed char>>());
    CHECK(schema_accepts<PositionalField<unsigned char>>());
    CHECK(schema_accepts<PositionalField<std::int8_t>>());
    CHECK(schema_accepts<PositionalField<std::uint8_t>>());
    CHECK(schema_accepts<PositionalField<float>>());
    CHECK(schema_accepts<PositionalField<double>>());
    CHECK(schema_accepts<PositionalField<long double>>());
    CHECK(schema_accepts<PositionalField<char>>());
    CHECK(schema_accepts<PositionalField<bool>>());
    CHECK(schema_accepts<PositionalField<std::string>>());
    CHECK(schema_accepts<PositionalField<Format>>());
    CHECK(schema_accepts<PositionalField<std::optional<Format>>>());
    CHECK(schema_accepts<PositionalField<std::vector<Format>>>());
    CHECK(schema_accepts<PositionalField<std::optional<bool>>>());
    CHECK(schema_accepts<PositionalField<std::vector<bool>>>());
    CHECK(schema_accepts<NamedField<std::optional<bool>>>());
    CHECK_FALSE(schema_accepts<NamedField<std::vector<bool>>>());
    CHECK_FALSE(schema_accepts<PositionalField<wchar_t>>());
    CHECK_FALSE(schema_accepts<PositionalField<char8_t>>());
    CHECK_FALSE(schema_accepts<PositionalField<char16_t>>());
    CHECK_FALSE(schema_accepts<PositionalField<char32_t>>());
    CHECK_FALSE(schema_accepts<PositionalField<const char *>>());
    CHECK_FALSE(schema_accepts<PositionalField<std::set<int>>>());
    CHECK_FALSE(schema_accepts<PositionalField<std::array<int, 2>>>());
    CHECK_FALSE(schema_accepts<PositionalField<std::optional<std::optional<int>>>>());
    CHECK_FALSE(schema_accepts<PositionalField<std::vector<std::optional<int>>>>());
    CHECK_FALSE(schema_accepts<PositionalField<std::vector<std::vector<int>>>>());
    CHECK_FALSE(schema_accepts<PositionalField<std::variant<int, double>>>());
}

TEST_CASE("structures reject unsupported members without ignoring them", "[schema][structures]") {
    struct Constructed {
        Constructed() {}
    };
    struct Base {};
    struct Derived : Base {
        int value;
    };
    union Union {
        int value;
    };
    struct Anonymous {
        union {
            int first;
            double second;
        };
    };
    struct Private {
    private:
        int value = 0;
    };
    struct Const {
        const int value = 1;
    };
    struct Volatile {
        volatile int value;
    };
    static int external;
    struct Reference {
        int &value = external;
    };
    struct Bitfield {
        unsigned value : 1;
    };
    struct Array {
        int value[2];
    };
    CHECK_FALSE(schema_accepts<Constructed>());
    CHECK_FALSE(schema_accepts<Derived>());
    CHECK_FALSE(schema_accepts<Union>());
    CHECK_FALSE(schema_accepts<Anonymous>());
    CHECK_FALSE(schema_accepts<Private>());
    CHECK_FALSE(schema_accepts<Const>());
    CHECK_FALSE(schema_accepts<Volatile>());
    CHECK_FALSE(schema_accepts<Reference>());
    CHECK_FALSE(schema_accepts<Bitfield>());
    CHECK_FALSE(schema_accepts<Array>());
    CHECK(schema_accepts<IgnoredMembers>());
}

TEST_CASE("field settings override global policies without changing actions", "[schema][policies]") {
    // clang-format off
    struct Fields {
        [[=clap::long_arg, =clap::on_repeat(clap::repeat_policy::last_wins)]] int value;
        [[=clap::long_arg, =clap::negative_names(false),
          =clap::short_arg('C', false)]] std::optional<bool> color;
        [[=clap::short_arg('v'), =clap::count, =clap::long_arg("quiet", 0)]] int verbosity;
        [[=clap::long_arg]] std::vector<int> number;
    };
    // clang-format on
    constexpr clap::settings strict{
        .on_repeat = clap::repeat_policy::error,
        .negative_names = true,
    };
    CHECK(schema_accepts<Fields, strict>());
    constexpr bool correct = [] consteval {
        const clap::detail::argument value(^^Fields::value, strict);
        const clap::detail::argument color(^^Fields::color, strict);
        const clap::detail::argument counter(^^Fields::verbosity, strict);
        return value.on_repeat == clap::repeat_policy::last_wins && color.names.size() == 2 &&
               counter.names[0].action == clap::detail::argument::Action::Increment &&
               counter.names[1].action == clap::detail::argument::Action::Constant;
    }();
    CHECK(correct);
    constexpr bool inverses = [] consteval {
        const clap::detail::argument field(^^Flags::color);
        return field.names.size() == 5 && field.names[3].name == "no-color" && field.names[4].name == "no-colour" &&
               !std::meta::extract<bool>(field.names[3].constant) && field.names[3].generated &&
               !field.names[2].generated;
    }();
    CHECK(inverses);
}

TEST_CASE("explicit empty labels and false overrides remain distinguishable", "[schema][metadata]") {
    // clang-format off
    struct Fields {
        [[=clap::value_name("")]] std::string input;
        [[=clap::long_arg, =clap::negative_names(false)]] bool color;
        [[=clap::long_arg, =clap::on_repeat(clap::repeat_policy::last_wins)]] int value;
    };
    struct WrongLabel { [[=clap::long_arg, =clap::value_name("")]] bool value; };
    struct WrongNegative { [[=clap::long_arg, =clap::negative_names(false)]] int value; };
    // clang-format on
    constexpr clap::settings options{
        .on_repeat = clap::repeat_policy::error,
        .negative_names = true,
    };
    constexpr bool correct = [] consteval {
        const clap::detail::argument input(^^Fields::input, options);
        const clap::detail::argument color(^^Fields::color, options);
        const clap::detail::argument value(^^Fields::value, options);
        return input.value_name.empty() && !color.negative_names && color.names.size() == 1 &&
               value.on_repeat == clap::repeat_policy::last_wins;
    }();
    CHECK(correct);
    CHECK(schema_accepts<Fields, options>());
    CHECK_FALSE(schema_accepts<WrongLabel>());
    CHECK_FALSE(schema_accepts<WrongNegative>());
}

TEST_CASE("string constants and static annotation text preserve their lengths", "[schema][text]") {
    // clang-format off
    struct Text {
        [[=clap::long_arg("constant", "default.txt"),
          =clap::long_arg("binary", "a\0b"),
          =clap::description("a description longer than the small string optimization buffer")]]
        std::optional<std::string> value;
    };
    struct InvalidName { [[=clap::long_arg("good\0bad")]] int value; };
    // clang-format on
    CHECK(schema_accepts<Text>());
    CHECK_FALSE(schema_accepts<InvalidName>());
    constexpr bool preserved = [] consteval {
        const clap::detail::argument field(^^Text::value);
        const auto text = std::meta::extract<clap::detail::static_text>(field.names[1].constant);
        return text.size == 3 && text.view()[1] == '\0' && text.view()[2] == 'b' && field.description.size() > 50;
    }();
    CHECK(preserved);
}

TEST_CASE("positional multiarg validation", "[validation][positional]") {
    struct OkEmpty {};
    CHECK(valid_positional(^^OkEmpty));

    // clang-format off
    struct OkNoPositional {
        [[=clap::long_arg]] int a;
    };
    // clang-format on
    CHECK(valid_positional(^^OkNoPositional));

    struct OkNoMultiArg {
        int a;
    };
    CHECK(valid_positional(^^OkNoMultiArg));

    struct OkOnlyMultiArg {
        std::vector<int> a;
    };
    CHECK(valid_positional(^^OkOnlyMultiArg));

    struct OkLastMultiArg {
        int a;
        int b;
        std::vector<int> c;
    };
    CHECK(valid_positional(^^OkLastMultiArg));

    struct ErrNotLastMultiArg {
        std::vector<int> a;
        int b;
    };
    CHECK_FALSE(valid_positional(^^ErrNotLastMultiArg));

    struct ErrMoreThan1MultiArg {
        std::vector<int> a;
        std::vector<int> b;
    };
    CHECK_FALSE(valid_positional(^^ErrMoreThan1MultiArg));
}

TEST_CASE("optional positional validation", "[validation][optional]") {
    struct OkEmpty {};
    CHECK(valid_optional(^^OkEmpty));

    struct OkOnlyOptional {
        std::optional<int> i;
    };
    CHECK(valid_optional(^^OkOnlyOptional));

    struct OkOnlyRequired {
        int i;
    };
    CHECK(valid_optional(^^OkOnlyRequired));

    struct OkAfter {
        int i;
        int j{};
    };
    CHECK(valid_optional(^^OkAfter));

    struct Ok2After {
        int i;
        int j{};
        int k{};
    };
    CHECK(valid_optional(^^Ok2After));

    struct ErrOptionalFirst {
        int i{};
        int j;
    };
    CHECK_FALSE(valid_optional(^^ErrOptionalFirst));

    struct ErrOptionalInBetween {
        int i;
        int j{};
        int k;
    };
    CHECK_FALSE(valid_optional(^^ErrOptionalInBetween));
}

TEST_CASE("positional layouts distinguish selectors and raw tails", "[schema][layout]") {
    // clang-format off
    struct Raw { [[=clap::remainder]] std::vector<std::string> tail; };
    struct RawWithNames {
        [[=clap::long_arg]] bool verbose;
        [[=clap::remainder]] std::vector<std::string> tail;
    };
    struct Prefix {
        [[=clap::long_arg]] bool verbose;
        std::string image;
        [[=clap::remainder]] std::vector<std::string> tail;
    };
    struct VectorPrefix {
        std::vector<std::string> files;
        [[=clap::remainder]] std::vector<std::string> tail;
    };
    struct WrongRaw { [[=clap::remainder]] std::vector<int> tail; };
    struct Child {};
    struct OptionalSelector {
        [[=clap::subcommand]] std::variant<std::monostate, Child> command;
    };
    struct WrongMonostate {
        [[=clap::subcommand]] std::variant<Child, std::monostate> command;
    };
    struct DuplicateMonostate {
        [[=clap::subcommand]] std::variant<std::monostate, std::monostate, Child> command;
    };
    struct AfterSelector {
        [[=clap::subcommand]] std::variant<Child> command;
        int tail;
    };
    struct DuplicateSelector {
        [[=clap::subcommand]] std::variant<Child> first;
        [[=clap::subcommand]] std::variant<Child> second;
    };
    // clang-format on
    CHECK(schema_accepts<Raw>());
    CHECK(schema_accepts<Raw, clap::settings{.version = "app 1"}>());
    CHECK(schema_accepts<Raw, clap::settings{.help = false}>());
    CHECK_FALSE(schema_accepts<RawWithNames>());
    CHECK(schema_accepts<Prefix>());
    CHECK_FALSE(schema_accepts<VectorPrefix>());
    CHECK_FALSE(schema_accepts<WrongRaw>());
    CHECK(schema_accepts<OptionalSelector>());
    CHECK_FALSE(schema_accepts<WrongMonostate>());
    CHECK_FALSE(schema_accepts<DuplicateMonostate>());
    CHECK_FALSE(schema_accepts<AfterSelector>());
    CHECK_FALSE(schema_accepts<DuplicateSelector>());
    constexpr bool optional = [] consteval {
        return clap::detail::argument(^^OptionalSelector::command).requirement ==
               clap::detail::argument::Requirement::Optional;
    }();
    CHECK(optional);
}

TEST_CASE("command and enumerator aliases replace inference unless requested", "[schema][aliases]") {
    // clang-format off
    struct [[=clap::command_name("remove"), =clap::command_name("rm")]] Remove {};
    struct [[=clap::command_name("remove")]] Other {};
    struct DuplicateCommands {
        [[=clap::subcommand]] std::variant<Remove, Other> command;
    };
    struct [[=clap::command_name("")]] EmptyName {};
    enum class DuplicateText {
        A [[=clap::enum_name("same")]],
        B [[=clap::enum_name("same")]]
    };
    struct EnumField { DuplicateText value; };
    // clang-format on
    constexpr bool names = [] consteval {
        const auto command = clap::detail::read_named_metadata(^^Remove, clap::detail::annotation_kind::command_name);
        const auto json = clap::detail::read_named_metadata(^^Format::Json, clap::detail::annotation_kind::enum_name);
        const auto yaml = clap::detail::read_named_metadata(^^Format::Yaml, clap::detail::annotation_kind::enum_name);
        return command.names == std::vector<std::string>{"remove", "rm"} &&
               json.names == std::vector<std::string>{"json", "application/json"} &&
               yaml.names == std::vector<std::string>{"yaml"};
    }();
    CHECK(names);
    CHECK_FALSE(schema_accepts<DuplicateCommands>());
    CHECK_FALSE(schema_accepts<EmptyName>());
    CHECK_FALSE(schema_accepts<EnumField>());
}

TEST_CASE("enumerator names infer kebab-case and apply replacement rules", "[schema][enum][names]") {
    // clang-format off
    enum class Implicit {
        VeryVerbose,
        HTTPServer,
        __number_of_lines,
        oneTwoTHREE
    };
    enum class Replacement {
        First [[=clap::enum_name("one")]],
        Second [[=clap::enum_name, =clap::enum_name("two")]]
    };
    enum class Duplicate {
        SomeValue,
        some_value
    };
    enum class DuplicateWithRenamed {
        SomeValue,
        AnotherValue [[=clap::enum_name("some-value")]],
    };
    struct ImplicitField { Implicit value; };
    struct ReplacementField { Replacement value; };
    struct DuplicateField { Duplicate value; };
    struct DuplicateFieldWithRenamed { DuplicateWithRenamed value; };
    // clang-format on
    constexpr bool names = [] consteval {
        using clap::detail::annotation_kind;
        using clap::detail::read_named_metadata;
        return read_named_metadata(^^Implicit::VeryVerbose, annotation_kind::enum_name).names ==
                   std::vector<std::string>{"very-verbose"} &&
               read_named_metadata(^^Implicit::HTTPServer, annotation_kind::enum_name).names ==
                   std::vector<std::string>{"http-server"} &&
               read_named_metadata(^^Implicit::__number_of_lines, annotation_kind::enum_name).names ==
                   std::vector<std::string>{"number-of-lines"} &&
               read_named_metadata(^^Implicit::oneTwoTHREE, annotation_kind::enum_name).names ==
                   std::vector<std::string>{"one-two-three"} &&
               read_named_metadata(^^Replacement::First, annotation_kind::enum_name).names ==
                   std::vector<std::string>{"one"} &&
               read_named_metadata(^^Replacement::Second, annotation_kind::enum_name).names ==
                   std::vector<std::string>{"second", "two"};
    }();
    CHECK(names);
    CHECK(schema_accepts<ImplicitField>());
    CHECK(schema_accepts<ReplacementField>());
    CHECK_FALSE(schema_accepts<DuplicateField>());
    CHECK_FALSE(schema_accepts<DuplicateFieldWithRenamed>());
}

TEST_CASE("command names use the long-name alphabet but enum text does not", "[schema][names]") {
    // clang-format off
    struct [[=clap::command_name("0.Read_More-2")]] Allowed {};
    struct [[=clap::command_name("-run")]] Hyphen {};
    struct [[=clap::command_name("_run")]] Underscore {};
    struct [[=clap::command_name(".run")]] Dot {};
    struct [[=clap::command_name("two words")]] Space {};
    struct [[=clap::command_name("run/command")]] Slash {};
    struct [[=clap::command_name("rún")]] Unicode {};
    enum class Text { Value [[=clap::enum_name("two words/例")]] };
    struct EnumField { Text value; };
    // clang-format on
    CHECK(schema_accepts<Allowed>());
    CHECK_FALSE(schema_accepts<Hyphen>());
    CHECK_FALSE(schema_accepts<Underscore>());
    CHECK_FALSE(schema_accepts<Dot>());
    CHECK_FALSE(schema_accepts<Space>());
    CHECK_FALSE(schema_accepts<Slash>());
    CHECK_FALSE(schema_accepts<Unicode>());
    CHECK(schema_accepts<EnumField>());
}

TEST_CASE("built-in settings validate enabled names and command scope", "[schema][settings]") {
    struct Empty {};
    CHECK(schema_accepts<Empty, clap::settings{.help = false, .help_names = {}}>());
    CHECK_FALSE(schema_accepts<Empty, clap::settings{.help_names = {}}>());
    CHECK_FALSE(schema_accepts<Empty, clap::settings{.version = "app", .version_names = {}}>());
    CHECK_FALSE(schema_accepts<Empty, clap::settings{.help_names = {clap::short_arg('1')}}>());
    CHECK_FALSE(schema_accepts<Empty, clap::settings{.help_names = {clap::long_arg("bad/name")}}>());
    CHECK_FALSE(schema_accepts<Empty, clap::settings{.version = "app", .version_names = {clap::long_arg("help")}}>());
    CHECK_FALSE(schema_accepts<Empty, clap::settings{.on_repeat = static_cast<clap::repeat_policy>(42)}>());
    // clang-format off
    struct Child { [[=clap::long_arg]] bool version; };
    struct Root { [[=clap::subcommand]] std::variant<Child> command; };
    // clang-format on
    CHECK(schema_accepts<Root, clap::settings{.version = "app"}>());
    CHECK_FALSE(schema_accepts<Child, clap::settings{.version = "app"}>());
}
