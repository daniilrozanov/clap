#include <clap/clap.h>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <set>
#include <string>
#include <string_view>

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

template <typename Text>
struct by_reference {};

template <typename Extra>
struct overloaded {};

struct from_view {
    from_view() = default;
    from_view(std::string_view);
    explicit from_view(int);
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

template <typename Text>
struct clap::scanner<custom_schema::by_reference<Text>> {
    static std::expected<custom_schema::by_reference<Text>, clap::scan_error> scan(Text &);
};

template <typename Extra>
struct clap::scanner<custom_schema::overloaded<Extra>> {
    using result = std::expected<custom_schema::overloaded<Extra>, clap::scan_error>;
    static result scan(std::string_view);
    static result scan(Extra);
};

template <>
struct clap::scanner<custom_schema::from_view> {
    static std::expected<custom_schema::from_view, clap::scan_error> scan(std::string_view);
};

template <>
struct clap::scanner<custom_schema::unassignable> {
    static std::expected<custom_schema::unassignable, clap::scan_error> scan(std::string_view) noexcept;
};

namespace {

consteval bool rejects_with(std::meta::info type, std::string_view message, clap::settings options = {}) {
    try {
        static_cast<void>(clap::detail::schema{type, options});
    } catch (const std::meta::exception &error) {
        return std::string_view(error.what()).contains(message);
    }
    return false;
}

TEST_CASE("help headings resolve scoped flatten defaults and command boundaries", "[schema][help][flatten]") {
    struct[[= clap::help_heading("Child category")]] child {
        int input;
    };
    struct inner {
        [[= clap::long_arg]] bool nested;
        [[ = clap::long_arg, = clap::help_heading("") ]] bool empty;
        [[ = clap::long_arg, = clap::help_heading("Leaf") ]] bool leaf;
    };
    struct[[= clap::help_heading("Type only")]] bundle {
        [[= clap::long_arg]] bool before;
        [[ = clap::flatten, = clap::help_heading("Nested") ]] inner nested;
        [[= clap::long_arg]] bool after;
        [[= clap::subcommand]] std::variant<child> command;
    };
    struct middle {
        [[= clap::flatten]] bundle group;
    };
    struct[[= clap::help_heading("Root")]] args {
        [[ = clap::flatten, = clap::help_heading("Outer") ]] middle group;
        [[= clap::long_arg]] bool sibling;
    };
    constexpr clap::help_schema schema{^^args};
    constexpr auto check = [](const clap::help_schema &value) {
        return value.help_heading() == "Root" && value.fields()[0].help_heading() == "Outer" &&
               value.fields()[1].help_heading() == "Nested" && value.fields()[2].help_heading() == "" &&
               value.fields()[3].help_heading() == "Leaf" && value.fields()[4].help_heading() == "Outer" &&
               value.fields()[5].help_heading() == "Outer" && !value.fields()[6].help_heading() &&
               value.commands()[0].child->help_heading() == "Child category" &&
               !value.commands()[0].child->fields()[0].help_heading();
    };
    static_assert(check(schema));
    CHECK(check(schema));
    struct unheaded {
        [[= clap::flatten]] bundle group;
    };
    constexpr clap::help_schema other{^^unheaded};
    CHECK_FALSE(other.fields()[0].help_heading());
}

struct heading_static {
    [[= clap::help_heading("A")]] static int value;
};

TEST_CASE("help heading applicability and singleton validation", "[schema][help][annotations]") {
    struct duplicate {
        [[ = clap::help_heading("A"), = clap::help_heading("B") ]] int value;
    };
    struct bare {
        [[= clap::help_heading]] int value;
    };
    struct method {
        [[= clap::help_heading("A")]] void function();
    };
    enum class enumerator {
        value[[= clap::help_heading("A")]]
    };
    enum class[[= clap::help_heading("A")]] enum_type {
        value
    };
    struct enum_field {
        enumerator value;
    };
    struct enum_type_field {
        enum_type value;
    };
    struct nested {
        struct[[= clap::help_heading("A")]] child {};
        [[ = clap::subcommand, = clap::help_heading("Choice") ]] std::variant<child> command;
    };
    struct remainder {
        int first;
        [[ = clap::remainder, = clap::help_heading("Tail") ]] std::vector<int> tail;
    };
    struct counter {
        [[ = clap::long_arg, = clap::count, = clap::help_heading("Count") ]] int count;
    };
    CHECK_FALSE(accepts(^^duplicate));
    CHECK_FALSE(accepts(^^bare));
    CHECK_FALSE(accepts(^^method));
    CHECK_FALSE(accepts(^^heading_static));
    CHECK(rejects_with(^^enum_field, "annotation is not applicable to this declaration on enumerator::value"));
    CHECK(rejects_with(^^enum_type_field, "annotation is not applicable to an enum type on enum_type"));
    CHECK(accepts(^^nested));
    CHECK(accepts(^^remainder));
    CHECK(accepts(^^counter));
}

template <typename T, clap::settings Settings = clap::settings{}>
consteval bool schema_accepts() {
    return accepts(^^T, Settings);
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

template <char Name>
struct short_field { [[=clap::short_arg(Name)]] bool value; };

template <typename T>
struct RemainderField { [[=clap::remainder]] T value; };

template <typename T>
struct flattened_field { [[=clap::flatten]] T value; };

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
        const char *not_an_argument;
    };
    int value;
};

struct MinimumStatic {
    [[= clap::min_items(1)]] static constexpr int value = 0;
};

struct schema_observation {
    std::size_t commands = 0;
    std::size_t fields = 0;
    std::size_t bindings = 0;
    std::size_t choices = 0;
    std::size_t aliases = 0;
    bool resolved_settings = true;
};

constexpr schema_observation inspect_schema(const clap::detail::schema &command) {
    schema_observation result{.commands = 1};
    result.resolved_settings =
        command.help_bindings().size() == 1 && command.help_bindings().front().name.view() == "usage";
    for (const auto index : command.indices()) {
        const auto &field = command.fields()[index];
        ++result.fields;
        result.bindings += command.bindings(field).size();
        result.choices += field.choices.view().size();
        for (const auto &choice : field.choices.view())
            result.aliases += choice.names.view().size();
        if (field.named() && !field.multiple())
            result.resolved_settings &= field.on_repeat == clap::repeat_policy::error;
        if (field.multiple())
            result.resolved_settings &= field.delimiter.view() == ":";
    }
    for (const auto &entry : command.commands()) {
        const auto child = inspect_schema(*entry.child);
        result.commands += child.commands;
        result.fields += child.fields;
        result.bindings += child.bindings;
        result.choices += child.choices;
        result.aliases += child.aliases;
        result.resolved_settings &= child.resolved_settings;
    }
    return result;
}

} // namespace

TEST_CASE("canonical schema supports constant and runtime traversal", "[schema][metadata]") {
    struct Child {
        [[= clap::long_arg]] std::optional<Format> format;
        std::vector<int> values;
    };
    struct Root {
        [[= clap::long_arg]] bool verbose;
        [[= clap::subcommand]] std::variant<std::monostate, Child> command;
    };
    static constexpr clap::settings options{.on_repeat = clap::repeat_policy::error,
                                            .delimiter = ":",
                                            .negative_names = true,
                                            .help_names = {clap::long_arg("usage")}};
    static constexpr auto &command = clap::detail::command_schema<Root, options>;
    constexpr auto compiled = inspect_schema(command);
    static_assert(compiled.commands == 2 && compiled.fields == 4 && compiled.bindings == 3 && compiled.choices == 3 &&
                  compiled.aliases == 4 && compiled.resolved_settings);
    const auto actual = inspect_schema(command);
    CHECK(actual.commands == compiled.commands);
    CHECK(actual.fields == compiled.fields);
    CHECK(actual.bindings == compiled.bindings);
    CHECK(actual.choices == compiled.choices);
    CHECK(actual.aliases == compiled.aliases);
    CHECK(actual.resolved_settings);
    CHECK(command.names().front().view() == "root");
    CHECK(command.position(1) == 0);
    CHECK(command.suffix_size() == 0);
    CHECK(command.help_command());
    const auto &child = *command.commands().front().child;
    CHECK(child.names().front().view() == "child");
    CHECK(command.commands().front().alternative == 1);
    CHECK(child.fields().front().identifier.view() == "format");
    CHECK(child.fields().front().is_enum);
    CHECK_FALSE(child.fields()[1].is_enum);
    CHECK(child.bindings(child.fields().front()).front().name.view() == "format");
    const auto choices = child.fields().front().choices.view();
    CHECK(choices[1].names.view()[1].view() == "application/json");
    CHECK(choices[2].description.view() == "YAML output.");
}

TEST_CASE("flatten expands metadata in declaration order within one command", "[schema][metadata][flatten]") {
    struct leaf {
        [[= clap::long_arg]] std::optional<Format> outputFormat;
        [[= clap::long_arg]] std::vector<int> values;
    };
    struct child {
        [[= clap::flatten]] leaf nested;
    };
    struct[[ = clap::command_name("reused"), = clap::description("Bundle description") ]] bundle {
        [[= clap::flatten]] leaf nested;
        [[= clap::subcommand]] std::variant<std::monostate, child> command;
    };
    struct root {
        [[= clap::long_arg]] bool before;
        [[= clap::flatten]] bundle nested;
        [[= clap::long_arg]] bool after;
    };
    static constexpr clap::settings options{
        .on_repeat = clap::repeat_policy::error, .delimiter = ":", .help_names = {clap::long_arg("usage")}};
    static constexpr auto &command = clap::detail::command_schema<root, options>;
    constexpr auto compiled = inspect_schema(command);
    static_assert(compiled.commands == 2 && compiled.fields == 7 && compiled.resolved_settings);
    CHECK(inspect_schema(command).fields == compiled.fields);
    CHECK(inspect_schema(command).resolved_settings);
    CHECK(command.names().front().view() == "root");
    CHECK(command.description().view().empty());
    CHECK(command.fields()[0].identifier.view() == "before");
    CHECK(command.fields()[1].identifier.view() == "outputFormat");
    CHECK(command.fields()[1].value_name.view() == "OUTPUT_FORMAT");
    CHECK(command.bindings(command.fields()[1]).front().name.view() == "output-format");
    CHECK(command.fields()[2].identifier.view() == "values");
    CHECK(command.fields()[3].kind == clap::detail::field_kind::selector);
    CHECK(command.fields()[4].identifier.view() == "after");
    CHECK(command.commands().front().child->names().front().view() == "child");
}

TEST_CASE("flatten requires a plain aggregate and explicit boundaries", "[schema][flatten]") {
    struct empty {};
    struct inner {
        int number;
    };
    struct implicit {
        inner nested;
    };
    struct explicit_boundary {
        [[= clap::flatten]] inner nested;
    };
    struct constructed {
        constructed() {}
    };
    struct base {};
    struct derived : base {};
    union union_type {
        int value;
    };
    struct bad_member {
        const int number = 1;
    };
    struct bitfield {
        unsigned number : 1;
    };
    struct bad_method {
        [[= clap::long_arg]] void method() {}
    };
    struct bad_nested {
        struct[[= clap::flatten]] nested {};
    };
    struct anonymous {
        [[= clap::flatten]] struct[[= clap::description("Unnamed bundle")]] {
            int number;
        } nested;
    };
    CHECK(schema_accepts<flattened_field<empty>>());
    CHECK(schema_accepts<flattened_field<explicit_boundary>>());
    CHECK(schema_accepts<anonymous>());
    CHECK_FALSE(schema_accepts<flattened_field<implicit>>());
    CHECK_FALSE(schema_accepts<flattened_field<int>>());
    CHECK_FALSE(schema_accepts<flattened_field<const inner>>());
    CHECK_FALSE(schema_accepts<flattened_field<volatile inner>>());
    CHECK_FALSE(schema_accepts<flattened_field<inner &>>());
    CHECK_FALSE(schema_accepts<flattened_field<inner[2]>>());
    CHECK_FALSE(schema_accepts<flattened_field<std::optional<inner>>>());
    CHECK_FALSE(schema_accepts<flattened_field<std::vector<inner>>>());
    CHECK_FALSE(schema_accepts<flattened_field<std::variant<inner>>>());
    CHECK_FALSE(schema_accepts<flattened_field<constructed>>());
    CHECK_FALSE(schema_accepts<flattened_field<derived>>());
    CHECK_FALSE(schema_accepts<flattened_field<union_type>>());
    CHECK_FALSE(schema_accepts<flattened_field<bad_member>>());
    CHECK_FALSE(schema_accepts<flattened_field<bitfield>>());
    CHECK_FALSE(schema_accepts<flattened_field<bad_method>>());
    CHECK_FALSE(schema_accepts<flattened_field<bad_nested>>());
}

TEST_CASE("flatten annotations enforce singleton and declaration applicability", "[schema][flatten]") {
    struct empty {};
    struct duplicate {
        [[ = clap::flatten, = clap::flatten ]] empty value;
    };
    struct described {
        [[ = clap::flatten, = clap::description("bundle") ]] empty value;
    };
    struct named {
        [[ = clap::flatten, = clap::long_arg ]] empty value;
    };
    struct positional {
        [[ = clap::flatten, = clap::value_name("BUNDLE") ]] empty value;
    };
    struct selector {
        [[ = clap::flatten, = clap::subcommand ]] empty value;
    };
    struct method {
        [[= clap::flatten]] void value() {}
    };
    struct[[= clap::flatten]] type {};
    struct foreign {
        [[ = clap::flatten, = 42 ]] empty value;
    };
    struct[[= clap::command_name("bad/name")]] bad_metadata {};
    CHECK_FALSE(schema_accepts<duplicate>());
    CHECK(rejects_with(^^described, "flatten only permits help_heading alongside it on described.value"));
    CHECK_FALSE(schema_accepts<named>());
    CHECK_FALSE(schema_accepts<positional>());
    CHECK_FALSE(schema_accepts<selector>());
    CHECK(rejects_with(^^method, "annotation is not applicable to a non-argument member on method::value"));
    CHECK_FALSE(schema_accepts<type>());
    CHECK_FALSE(schema_accepts<flattened_field<bad_metadata>>());
    CHECK(schema_accepts<foreign>());
}

TEST_CASE("flatten checks names and layout across aggregate boundaries", "[schema][flatten]") {
    struct names {
        [[ = clap::long_arg, = clap::short_arg('c') ]] bool color;
    };
    struct nested {
        [[= clap::flatten]] names inner;
    };
    struct direct_collision {
        [[= clap::long_arg]] bool color;
        [[= clap::flatten]] names bundle;
    };
    struct bundles_collision {
        [[= clap::flatten]] names first;
        [[= clap::flatten]] nested second;
    };
    struct generated_collision {
        [[= clap::flatten]] names bundle;
        [[= clap::long_arg("no-color")]] bool other;
    };
    struct short_collision {
        [[= clap::flatten]] names bundle;
        [[= clap::short_arg('c')]] bool other;
    };
    CHECK_FALSE(schema_accepts<direct_collision>());
    CHECK(rejects_with(^^bundles_collision, "--color: bundles_collision.first.color (inferred long_arg) conflicts with "
                                            "bundles_collision.second.inner.color (inferred long_arg)"));
    CHECK_FALSE(schema_accepts<generated_collision, clap::settings{.negative_names = true}>());
    CHECK_FALSE(schema_accepts<short_collision>());
    CHECK_FALSE(schema_accepts<nested, clap::settings{.help_names = {clap::long_arg("color")}}>());
    struct required {
        int value;
    };
    struct optional_first {
        std::optional<int> first;
        [[= clap::flatten]] required bundle;
    };
    struct vector {
        std::vector<int> values;
    };
    struct two_vectors {
        [[= clap::flatten]] vector bundle;
        std::vector<int> other;
    };
    struct optional_suffix {
        [[= clap::flatten]] vector bundle;
        std::optional<int> last;
    };
    struct child {};
    struct selection {
        [[= clap::subcommand]] std::variant<child> command;
    };
    struct after_selector {
        [[= clap::flatten]] selection bundle;
        int last;
    };
    struct optional_prefix {
        std::optional<int> first;
        [[= clap::flatten]] selection bundle;
    };
    struct raw_fragment {
        [[= clap::long_arg]] bool verbose;
        [[= clap::remainder]] std::vector<int> tail;
    };
    struct prefixed {
        int first;
        [[= clap::flatten]] raw_fragment bundle;
    };
    CHECK(rejects_with(^^optional_first, "optional_first.bundle.value follows optional_first.first"));
    CHECK_FALSE(schema_accepts<two_vectors>());
    CHECK_FALSE(schema_accepts<optional_suffix>());
    CHECK(rejects_with(^^after_selector, "after_selector.last follows after_selector.bundle.command"));
    CHECK_FALSE(schema_accepts<optional_prefix>());
    CHECK(rejects_with(^^flattened_field<raw_fragment>,
                       "flattened_field.value.tail conflicts with flattened_field.value.verbose"));
    CHECK(schema_accepts<prefixed>());
}

TEST_CASE("aliases retain individual actions and optional element types", "[schema][metadata]") {
    constexpr bool correct = [] consteval {
        constexpr clap::detail::schema command{^^Mixed};
        const auto &field = command.fields()[0];
        const auto names = command.bindings(field);
        using Action = clap::detail::binding_action;
        return std::same_as<clap::detail::field_value<Mixed, command.fields()[0]>, Format> && names.size() == 3 &&
               names[0].action == Action::value && names[1].action == Action::value &&
               names[2].action == Action::constant &&
               std::meta::extract<Format>(clap::detail::binding_constant(^^Mixed::format, names[2])) == Format::Json &&
               field.description.view() == "Output format." && field.value_name.view() == "FORMAT";
    }();
    CHECK(correct);
    CHECK(schema_accepts<Mixed>());
    CHECK(schema_accepts<Flags>());
    constexpr bool labels = [] consteval {
        const clap::detail::schema command{^^Labels};
        const auto &output = command.fields()[0];
        const auto &speed = command.fields()[1];
        return output.value_name.view() == "OUTPUT_FILE" && speed.required;
    }();
    CHECK(labels);
}

TEST_CASE("enum_flags requires one marker and a nonempty single enum receiver", "[schema][enum]") {
    enum class empty : std::uint8_t {
    };
    struct no_choices {
        [[= clap::enum_flags]] empty output;
    };
    struct collection {
        [[= clap::enum_flags]] std::vector<Format> outputs;
    };
    struct duplicate {
        [[ = clap::enum_flags, = clap::enum_flags ]] Format output;
    };
    struct counter {
        [[ = clap::enum_flags, = clap::count ]] Format output;
    };
    struct inverse {
        [[ = clap::enum_flags, = clap::negative_names(true) ]] Format output;
    };
    CHECK_FALSE(schema_accepts<no_choices>());
    CHECK_FALSE(schema_accepts<collection>());
    CHECK_FALSE(schema_accepts<duplicate>());
    CHECK_FALSE(schema_accepts<counter>());
    CHECK_FALSE(schema_accepts<inverse>());
}

TEST_CASE("an empty text alias is valid for scanning but cannot name an enum flag", "[schema][enum]") {
    enum class mode : std::uint8_t {
        automatic[[= clap::enum_name("")]]
    };
    struct flags {
        [[= clap::enum_flags]] mode selection;
    };
    CHECK(schema_accepts<NamedField<mode>>());
    CHECK_FALSE(schema_accepts<flags>());
}

TEST_CASE("flattened enum flags share the command's long names with other fields and builtins",
          "[schema][enum][flatten]") {
    enum class mode : std::uint8_t {
        no_cache,
        status
    };
    struct bundle {
        [[= clap::enum_flags]] mode selection;
    };
    struct args {
        [[= clap::flatten]] bundle options;
        [[= clap::long_arg]] bool cache;
    };
    struct inferred_collision {
        [[= clap::flatten]] bundle options;
        [[= clap::long_arg]] bool status;
    };
    struct mixed {
        [[ = clap::enum_flags, = clap::long_arg ]] std::optional<mode> status;
    };
    CHECK(schema_accepts<args>());
    CHECK(rejects_with(^^inferred_collision,
                       "--status: inferred_collision.options.selection (generated from mode::status by enum_flags) "
                       "conflicts with inferred_collision.status (inferred long_arg)"));
    CHECK(rejects_with(^^mixed, "--status: mixed.status (generated from mode::status by enum_flags) conflicts with "
                                "mixed.status (inferred long_arg)"));
    CHECK_FALSE(schema_accepts<args, clap::settings{.negative_names = true}>());
    CHECK_FALSE(schema_accepts<args, clap::settings{.help_names = {clap::long_arg("status")}}>());
    CHECK(schema_accepts<args, clap::settings{.help = false, .help_names = {clap::long_arg("status")}}>());
}

TEST_CASE("constant compatibility follows copy-initialization", "[schema][constant]") {
    struct literal {
        [[= clap::long_arg("preset", "-")]] custom_schema::from_view value;
    };
    struct view {
        [[= clap::long_arg("preset", std::string_view{"-"})]] custom_schema::from_view value;
    };
    CHECK_FALSE(schema_accepts<literal>());
    CHECK(schema_accepts<view>());
    CHECK_FALSE(schema_accepts<ConstantField<custom_schema::from_view, 7>>());
    struct explicit_flag {
        explicit constexpr operator bool() const noexcept { return true; }
    };
    CHECK_FALSE(schema_accepts<ConstantField<bool, explicit_flag{}>, clap::settings{.negative_names = true}>());
    CHECK(schema_accepts<ConstantField<unsigned, 0>>());
    CHECK(schema_accepts<ConstantField<unsigned, -1>>());
    CHECK(schema_accepts<ConstantField<int, 1.5>>());
    CHECK(schema_accepts<ConstantField<int, 1.0>>());
    CHECK(schema_accepts<ConstantField<double, 3>>());
    CHECK(schema_accepts<ConstantField<float, 3.14>>());
    CHECK(schema_accepts<ConstantField<float, 3.14f>>());
    CHECK(schema_accepts<ConstantField<bool, false>>());
    CHECK(schema_accepts<ConstantField<bool, 0>>());
    CHECK(schema_accepts<ConstantField<Format, Format::Json>>());
    CHECK(rejects_with(^^ConstantField<Format, 1>,
                       R"(clap: incompatible constant for "--constant" on ConstantField.value: int)"));
    struct text_constant {
        [[ = clap::long_arg, = clap::short_arg('f', "fast") ]] std::optional<int> speed;
    };
    CHECK(rejects_with(^^text_constant, R"(clap: incompatible constant for "-f" on text_constant.speed: )"
                                        "text is not implicitly convertible to int"));
    CHECK(rejects_with(^^ConstantField<std::vector<int>, 1>,
                       "constants cannot target collections on ConstantField.value"));
    CHECK(schema_accepts<ConstantField<signed char, -128>>());
    CHECK(schema_accepts<ConstantField<signed char, -129>>());
    CHECK(schema_accepts<ConstantField<unsigned char, 255>>());
    CHECK(schema_accepts<ConstantField<unsigned char, 256>>());
    CHECK(schema_accepts<ConstantField<double, 9007199254740992ULL>>());
    CHECK(schema_accepts<ConstantField<double, 9007199254740993ULL>>());
    CHECK(schema_accepts<ConstantField<long long, 9223372036854775808.0>>());
    CHECK(schema_accepts<ConstantField<long long, -9223372036854775808.0>>());
    CHECK(schema_accepts<ConstantField<unsigned long long, 18446744073709551616.0>>());
    CHECK(schema_accepts<ConstantField<unsigned, -0.5>>());
    CHECK(schema_accepts<ConstantField<float, std::numeric_limits<double>::max()>>());
}

TEST_CASE("character array constants require a final null terminator", "[schema][constant]") {
    static constexpr char bytes[]{'a', 'b', 'c'};
    static char buffer[]{'a', 'b', 'c'};
    constexpr char *address = buffer;
    struct mutable_pointer {
        [[= clap::long_arg("text", address)]] std::string_view text;
    };
    struct unsafe {
        [[= clap::long_arg("path", bytes)]] std::filesystem::path path;
    };
    struct unterminated_string {
        [[= clap::long_arg("text", bytes)]] std::string text;
    };
    struct unterminated_view {
        [[= clap::short_arg('v', bytes)]] std::optional<std::string_view> view;
    };
    struct bounded {
        [[= clap::long_arg("path", std::string_view{bytes, 3})]] std::filesystem::path path;
    };
    CHECK(rejects_with(^^mutable_pointer, "mutable character pointer constant on mutable_pointer.text"));
    CHECK(rejects_with(^^unsafe, "character array constant requires a final null terminator on unsafe.path"));
    CHECK_FALSE(schema_accepts<unterminated_string>());
    CHECK_FALSE(schema_accepts<unterminated_view>());
    CHECK(schema_accepts<bounded>());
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
    struct MixedRoles { [[=clap::count, =clap::remainder]] std::vector<int> tail; };
    struct NamedTail { [[=clap::long_arg, =clap::remainder]] std::vector<int> tail; };
    struct Unsupported { const char *value; };
    struct Nested { std::optional<std::vector<int>> value; };
    // clang-format on
    CHECK_FALSE(schema_accepts<Duplicate>());
    CHECK_FALSE(schema_accepts<WrongRepeat>());
    CHECK(rejects_with(^^WrongNegative, "negative names override requires a Boolean flag on WrongNegative.value"));
    CHECK(rejects_with(^^WrongLabel, "value_name requires input consumption on WrongLabel.value"));
    CHECK_FALSE(schema_accepts<ConstantLabel>());
    CHECK(rejects_with(^^WrongTarget, "annotation is not applicable to a field on WrongTarget.value"));
    CHECK(rejects_with(^^MixedRoles, "incompatible field roles on MixedRoles.tail"));
    CHECK(rejects_with(^^NamedTail, "names are not applicable to selector or remainder on NamedTail.tail"));
    CHECK_FALSE(schema_accepts<Unsupported>());
    CHECK_FALSE(schema_accepts<Nested>());
}

TEST_CASE("delimiter annotations require ordinary vectors and an explicit argument", "[schema][delimiter]") {
    struct Scalar {
        [[= clap::delimiter(",")]] std::string value;
    };
    struct DisabledScalar {
        [[= clap::delimiter(clap::no_delim)]] int value;
    };
    struct Optional {
        [[= clap::delimiter("")]] std::optional<int> value;
    };
    struct Raw {
        [[ = clap::remainder, = clap::delimiter(clap::no_delim) ]] std::vector<std::string> value;
    };
    struct Duplicate {
        [[ = clap::delimiter(","), = clap::delimiter("") ]] std::vector<int> value;
    };
    struct Bare {
        [[= clap::delimiter]] std::vector<int> value;
    };
    struct[[= clap::delimiter(",")]] Command {};
    enum class Choice : std::uint8_t {
        value[[= clap::delimiter(",")]]
    };
    struct Enumeration {
        Choice value;
    };
    struct Method {
        [[= clap::delimiter(",")]] void method() {}
    };
    struct Child {};
    struct Selector {
        [[ = clap::subcommand, = clap::delimiter(",") ]] std::variant<Child> command;
    };
    struct ShorthandScalar {
        [[= clap::no_delim]] int value;
    };
    struct ShorthandRaw {
        [[ = clap::remainder, = clap::no_delim ]] std::vector<std::string> value;
    };
    struct ShorthandDuplicate {
        [[ = clap::no_delim, = clap::no_delim ]] std::vector<int> value;
    };
    struct ShorthandMixed {
        [[ = clap::delimiter(","), = clap::no_delim ]] std::vector<int> value;
    };
    CHECK_FALSE(schema_accepts<Scalar>());
    CHECK_FALSE(schema_accepts<DisabledScalar>());
    CHECK_FALSE(schema_accepts<Optional>());
    CHECK_FALSE(schema_accepts<Raw>());
    CHECK_FALSE(schema_accepts<Duplicate>());
    CHECK_FALSE(schema_accepts<Bare>());
    CHECK_FALSE(schema_accepts<Command>());
    CHECK_FALSE(schema_accepts<Enumeration>());
    CHECK_FALSE(schema_accepts<Method>());
    CHECK_FALSE(schema_accepts<Selector>());
    CHECK_FALSE(schema_accepts<ShorthandScalar>());
    CHECK_FALSE(schema_accepts<ShorthandRaw>());
    CHECK_FALSE(schema_accepts<ShorthandDuplicate>());
    CHECK_FALSE(schema_accepts<ShorthandMixed>());
}

TEST_CASE("schema checks the full delimiter length before applying overrides", "[schema][delimiter]") {
    struct Disabled {
        [[= clap::no_delim]] std::vector<int> values;
    };
    struct Custom {
        [[ = clap::long_arg, = clap::delimiter("a\0b") ]] std::vector<int> values;
    };
    CHECK_FALSE(schema_accepts<Disabled, clap::settings{.delimiter = "a\0b"}>());
    CHECK_FALSE(schema_accepts<Custom>());
}

TEST_CASE("schema resolves vector delimiters from settings and annotations", "[schema][metadata][delimiter]") {
    struct Fields {
        [[= clap::long_arg]] std::vector<int> inherited;
        [[ = clap::long_arg, = clap::delimiter(":") ]] std::vector<int> custom;
        [[ = clap::long_arg, = clap::delimiter(clap::no_delim) ]] std::vector<int> disabled;
        [[ = clap::long_arg, = clap::delimiter("") ]] std::vector<int> empty;
        [[= clap::long_arg]] std::optional<std::string> scalar;
        [[= clap::delimiter(";")]] std::vector<bool> positional;
        [[ = clap::long_arg, = clap::no_delim ]] std::vector<int> shorthand;
    };
    constexpr auto checks = [] consteval {
        const clap::detail::schema defaults{^^Fields};
        const clap::detail::schema custom{^^Fields,
                                          {
                                              .delimiter = "|"}};
        const clap::detail::schema disabled{^^Fields,
                                            {
                                                .delimiter = clap::no_delim}};
        return std::array{
            defaults.fields()[0].delimiter.view() == ",",
            custom.fields()[0].delimiter.view() == "|",
            disabled.fields()[0].delimiter.view().empty(),
            disabled.fields()[1].delimiter.view() == ":",
            defaults.fields()[2].delimiter.view().empty(),
            defaults.fields()[3].delimiter.view().empty(),
            defaults.fields()[4].delimiter.view().empty(),
            disabled.fields()[5].delimiter.view() == ";",
            defaults.fields()[5].kind == clap::detail::field_kind::positional,
            defaults.fields()[6].delimiter.view().empty(),
            custom.fields()[6].delimiter.view().empty(),
        };
    }();
    for (const bool check : checks)
        CHECK(check);
}

TEST_CASE("min_items applies only to ordinary positional vectors", "[schema][min_items]") {
    struct Scalar {
        [[= clap::min_items(1)]] int value;
    };
    struct Optional {
        [[= clap::min_items(1)]] std::optional<int> value;
    };
    struct Named {
        [[ = clap::long_arg, = clap::min_items(1) ]] std::vector<int> value;
    };
    struct NamedZero {
        [[ = clap::short_arg('v'), = clap::min_items(0) ]] std::vector<int> value;
    };
    struct Counter {
        [[ = clap::long_arg, = clap::count, = clap::min_items(1) ]] int value;
    };
    struct Flag {
        [[ = clap::long_arg, = clap::min_items(1) ]] bool value;
    };
    struct Raw {
        [[ = clap::remainder, = clap::min_items(1) ]] std::vector<int> value;
    };
    struct Child {};
    struct Selector {
        [[ = clap::subcommand, = clap::min_items(1) ]] std::variant<Child> value;
    };
    struct[[= clap::min_items(1)]] Command {};
    enum class Choice : std::uint8_t {
        value[[= clap::min_items(1)]]
    };
    struct Enumeration {
        Choice value;
    };
    struct Method {
        [[= clap::min_items(1)]] void method() {}
    };
    CHECK_FALSE(schema_accepts<Scalar>());
    CHECK_FALSE(schema_accepts<Optional>());
    CHECK_FALSE(schema_accepts<Named>());
    CHECK_FALSE(schema_accepts<NamedZero>());
    CHECK_FALSE(schema_accepts<Counter>());
    CHECK_FALSE(schema_accepts<Flag>());
    CHECK_FALSE(schema_accepts<Raw>());
    CHECK_FALSE(schema_accepts<Selector>());
    CHECK_FALSE(schema_accepts<Command>());
    CHECK_FALSE(schema_accepts<Enumeration>());
    CHECK_FALSE(schema_accepts<Method>());
    CHECK_FALSE(schema_accepts<MinimumStatic>());
}

TEST_CASE("min_items requires one explicit nonnegative size", "[schema][min_items]") {
    struct Duplicate {
        [[ = clap::min_items(0), = clap::min_items(1) ]] std::vector<int> value;
    };
    struct Bare {
        [[= clap::min_items]] std::vector<int> value;
    };
    struct Negative {
        [[= clap::min_items(-1)]] std::vector<int> value;
    };
    struct Maximum {
        [[= clap::min_items(std::numeric_limits<std::size_t>::max())]] std::vector<int> value;
    };
    CHECK_FALSE(schema_accepts<Duplicate>());
    CHECK_FALSE(schema_accepts<Bare>());
    CHECK_FALSE(schema_accepts<Negative>());
    CHECK(schema_accepts<Maximum>());
}

TEST_CASE("minimum metadata preserves positional vector layouts", "[schema][metadata][min_items]") {
    struct Omitted {
        std::vector<int> values;
        int tail;
    };
    struct Zero {
        [[= clap::min_items(0)]] std::vector<int> values;
        int tail;
    };
    struct Minimum {
        [[ = clap::min_items(2), = clap::delimiter(":") ]] std::vector<int> values;
        int tail;
    };
    struct Prefix {
        std::optional<int> first;
        int second = 1;
        [[= clap::min_items(1)]] std::vector<bool> values;
    };
    constexpr auto checks = [] consteval {
        const clap::detail::schema omitted{^^Omitted};
        const clap::detail::schema zero{^^Zero};
        const clap::detail::schema minimum{^^Minimum};
        const clap::detail::schema prefix{^^Prefix};
        return std::array{
            omitted.fields()[0].min_items == 0,
            zero.fields()[0].min_items == 0,
            minimum.fields()[0].min_items == 2,
            minimum.fields()[0].kind == clap::detail::field_kind::positional,
            minimum.fields()[0].shape == clap::detail::receiver_shape::collection,
            minimum.fields()[0].delimiter.view() == ":",
            minimum.fields()[1].required && minimum.suffix_size() == 1,
            prefix.fields()[2].min_items == 1 && prefix.suffix_size() == 0,
        };
    }();
    for (const bool check : checks)
        CHECK(check);
    struct OptionalSuffix {
        [[= clap::min_items(1)]] std::vector<int> values;
        std::optional<int> tail;
    };
    struct DefaultSuffix {
        [[= clap::min_items(1)]] std::vector<int> values;
        int tail = 0;
    };
    struct OptionalPrefix {
        std::optional<int> prefix;
        [[= clap::min_items(1)]] std::vector<int> values;
        int tail;
    };
    struct DefaultPrefix {
        int prefix = 0;
        [[= clap::min_items(1)]] std::vector<int> values;
        int tail;
    };
    struct SecondVector {
        [[= clap::min_items(1)]] std::vector<int> values;
        std::vector<int> tail;
    };
    struct Child {};
    struct Selector {
        [[= clap::min_items(1)]] std::vector<int> values;
        [[= clap::subcommand]] std::variant<Child> tail;
    };
    struct Raw {
        [[= clap::min_items(1)]] std::vector<int> values;
        [[= clap::remainder]] std::vector<int> tail;
    };
    CHECK_FALSE(schema_accepts<OptionalSuffix>());
    CHECK_FALSE(schema_accepts<DefaultSuffix>());
    CHECK_FALSE(schema_accepts<OptionalPrefix>());
    CHECK_FALSE(schema_accepts<DefaultPrefix>());
    CHECK_FALSE(schema_accepts<SecondVector>());
    CHECK_FALSE(schema_accepts<Selector>());
    CHECK_FALSE(schema_accepts<Raw>());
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
    struct Basic {
        [[ = 17, = clap::description("Readable"), = clap::short_arg, = clap::long_arg ]] bool human_readable;
    };
    CHECK(rejects_with(^^Basic, "-h: Basic.human_readable (inferred short_arg) conflicts with built-in help "
                                "(settings::help_names[0])"));
    CHECK(rejects_with(^^Basic,
                       "-H: built-in help (settings::help_names[0]) conflicts with built-in help "
                       "(settings::help_names[1])",
                       {
                           .help = false, .help_names = {clap::short_arg('H'), clap::short_arg('H')}}));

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
    constexpr clap::settings reserved{.negative_names = true, .help_names = {clap::long_arg("no-constant")}};
    CHECK_FALSE(schema_accepts<ConstantField<bool, 2>, reserved>());
    CHECK(schema_accepts<ConstantField<bool, 0>, reserved>());
    CHECK(schema_accepts<ConstantField<int, 2>, reserved>());
}

TEST_CASE("digit short aliases retain explicit bindings and collision rules", "[schema][names]") {
    struct digits {
        [[= clap::short_arg('1')]] bool flag;
        [[= clap::short_arg('9', 42)]] int preset;
    };
    struct duplicate {
        [[ = clap::short_arg('1'), = clap::short_arg('1', false) ]] bool flag;
    };
    struct shared {
        [[= clap::short_arg('1')]] bool first;
        [[= clap::short_arg('1')]] bool second;
    };
    constexpr auto bindings = [] consteval {
        const clap::detail::schema command{^^digits};
        const auto flag = command.bindings(command.fields()[0]).front();
        const auto preset = command.bindings(command.fields()[1]).front();
        return flag.is_short && flag.name.view() == "1" && flag.action == clap::detail::binding_action::set_true &&
               std::meta::extract<bool>(clap::detail::binding_constant(^^digits::flag, flag)) && preset.is_short &&
               preset.name.view() == "9" && preset.action == clap::detail::binding_action::constant &&
               std::meta::extract<int>(clap::detail::binding_constant(^^digits::preset, preset)) == 42;
    }();
    CHECK(bindings);
    CHECK_FALSE(schema_accepts<duplicate>());
    CHECK_FALSE(schema_accepts<shared>());
    CHECK_FALSE(schema_accepts<digits, clap::settings{.help_names = {clap::short_arg('1')}}>());
    CHECK(schema_accepts<digits, clap::settings{.help = false, .help_names = {clap::short_arg('1')}}>());
    CHECK_FALSE(schema_accepts<digits, clap::settings{.help_names = {clap::short_arg('9')}}>());
}

TEST_CASE("short names accept visible ASCII except hyphen", "[schema][names]") {
    static constexpr std::string_view names =
        "!\"#$%&'()*+,./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~";
    template for (constexpr char name : names) {
        INFO("short name: " << name);
        CHECK(schema_accepts<short_field<name>, clap::settings{.help = false}>());
    }
}

TEST_CASE("invalid short names are rejected on fields and help", "[schema][names]") {
    struct empty {};
    CHECK(rejects_with(^^empty, R"(invalid short name "\x80" on built-in help (settings::help_names[0]))",
                       {
                           .help = false, .help_names = {clap::short_arg('\x80')}}));
    static constexpr std::array names{'\0', '\t', '\n', '\x1f', ' ', '-', '\x7f', '\x80', '\xff'};
    template for (constexpr char name : names) {
        INFO("short name byte: " << static_cast<unsigned>(static_cast<unsigned char>(name)));
        CHECK_FALSE(schema_accepts<short_field<name>>());
        constexpr clap::settings help{.help_names = {clap::short_arg(name)}};
        constexpr clap::settings disabled_help{.help = false, .help_names = {clap::short_arg(name)}};
        CHECK_FALSE(schema_accepts<empty, help>());
        CHECK_FALSE(schema_accepts<empty, disabled_help>());
    }
}

TEST_CASE("punctuation short aliases participate in collision checks", "[schema][names]") {
    struct duplicate {
        [[ = clap::short_arg('#'), = clap::short_arg('#', false) ]] bool flag;
    };
    struct shared {
        [[= clap::short_arg('#')]] bool first;
        [[= clap::short_arg('#')]] bool second;
    };
    struct empty {};
    CHECK_FALSE(schema_accepts<duplicate>());
    CHECK_FALSE(schema_accepts<shared>());
    CHECK_FALSE(schema_accepts<short_field<'?'>, clap::settings{.help_names = {clap::short_arg('?')}}>());
    CHECK(schema_accepts<short_field<'?'>, clap::settings{.help = false, .help_names = {clap::short_arg('?')}}>());
    CHECK_FALSE(schema_accepts<empty, clap::settings{.help_names = {clap::short_arg('?'), clap::short_arg('?')}}>());
}

TEST_CASE("built-in help reserves command names and aliases recursively", "[schema][commands][help]") {
    struct Help {};
    struct[[ = clap::command_name("run"), = clap::command_name("help") ]] Alias {};
    struct Root {
        [[= clap::subcommand]] std::variant<Help> command;
    };
    struct Branch {
        [[= clap::subcommand]] std::variant<Alias> command;
    };
    struct Tree {
        [[= clap::subcommand]] std::variant<std::monostate, Branch> command;
    };
    CHECK_FALSE(schema_accepts<Root>());
    CHECK_FALSE(schema_accepts<Tree>());
    CHECK(schema_accepts<Help>());
    CHECK(schema_accepts<Root, clap::settings{.help = false}>());
    CHECK(schema_accepts<Tree, clap::settings{.help = false}>());
    CHECK_FALSE(schema_accepts<Tree, clap::settings{.help_names = {clap::long_arg("usage")}}>());
}

TEST_CASE("command trees validate unselected alternatives and selectors", "[schema][commands]") {
    // clang-format off
    struct [[=clap::command_name, =clap::command_name("a")]] Add { std::string file; };
    struct List { [[=clap::long_arg]] bool all; };
    struct Root { [[=clap::subcommand]] std::variant<std::monostate, Add, List> command; };
    struct InvalidChild { std::vector<bool> values; [[=clap::long_arg]] const char *bad; };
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

TEST_CASE("scanners require a by-value signature and an unambiguous call", "[schema][types]") {
    CHECK_FALSE(schema_accepts<PositionalField<custom_schema::by_reference<std::string_view>>>());
    CHECK_FALSE(schema_accepts<PositionalField<custom_schema::by_reference<const std::string_view>>>());
    CHECK_FALSE(schema_accepts<PositionalField<custom_schema::overloaded<std::string_view &&>>>());
    CHECK(schema_accepts<PositionalField<custom_schema::overloaded<int>>>());
}

TEST_CASE("supported receiver forms are classified by type rather than range", "[schema][types]") {
    CHECK(schema_accepts<PositionalField<custom_schema::value>>());
    CHECK(schema_accepts<NamedField<custom_schema::value>>());
    CHECK(schema_accepts<NamedField<std::optional<custom_schema::value>>>());
    CHECK(schema_accepts<NamedField<std::vector<custom_schema::value>>>());
    CHECK(rejects_with(^^NamedField<custom_schema::constructed>,
                       "unsupported value receiver custom_schema::constructed on NamedField.value: "
                       "missing or invalid clap::scanner<custom_schema::constructed>"));
    CHECK(rejects_with(^^NamedField<custom_schema::unassignable>,
                       "on NamedField.value: cannot assign the scanned value"));
    CHECK_FALSE(schema_accepts<NamedField<std::optional<custom_schema::unassignable>>>());
    CHECK(schema_accepts<NamedField<std::vector<custom_schema::unassignable>>>());
    constexpr auto shape = clap::detail::schema{^^NamedField<custom_schema::value>}.fields()[0].shape;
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
    CHECK(schema_accepts<PositionalField<std::string_view>>());
    CHECK(schema_accepts<PositionalField<std::optional<std::string_view>>>());
    CHECK(schema_accepts<PositionalField<std::vector<std::string_view>>>());
    CHECK(schema_accepts<NamedField<std::string_view>>());
    CHECK(schema_accepts<NamedField<std::optional<std::string_view>>>());
    CHECK(schema_accepts<NamedField<std::vector<std::string_view>>>());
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
    CHECK_FALSE(schema_accepts<PositionalField<char *>>());
    CHECK_FALSE(schema_accepts<PositionalField<std::set<int>>>());
    CHECK_FALSE(schema_accepts<PositionalField<std::array<int, 2>>>());
    CHECK_FALSE(schema_accepts<PositionalField<std::optional<std::optional<int>>>>());
    CHECK(
        rejects_with(^^PositionalField<std::vector<std::optional<int>>>, "on PositionalField.value: nested wrappers"));
    CHECK_FALSE(schema_accepts<PositionalField<std::vector<std::vector<int>>>>());
    CHECK(rejects_with(^^PositionalField<std::variant<int, double>>,
                       "on PositionalField.value: variant requires subcommand"));
}

TEST_CASE("string view metadata preserves scalar optional and collection roles", "[schema][metadata][string_view]") {
    struct args {
        std::string_view input;
        [[= clap::long_arg]] std::string_view output = "default";
        [[= clap::long_arg]] std::optional<std::string_view> label;
        std::vector<std::string_view> rest;
    };
    constexpr bool correct = [] consteval {
        constexpr clap::detail::schema command{^^args};
        const auto fields = command.fields();
        return fields[0].required && fields[0].shape == clap::detail::receiver_shape::scalar && !fields[1].required &&
               fields[1].kind == clap::detail::field_kind::named &&
               fields[2].shape == clap::detail::receiver_shape::optional && !fields[2].required &&
               fields[3].shape == clap::detail::receiver_shape::collection && !fields[3].required &&
               std::same_as<clap::detail::field_value<args, command.fields()[3]>, std::string_view> &&
               fields[3].delimiter.view() == ",";
    }();
    CHECK(correct);
}

TEST_CASE("structures reject unsupported members without ignoring them", "[schema][structures]") {
    struct Constructed {
        Constructed() {}
    };
    struct Uninitialized {
        int &value;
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
    CHECK(rejects_with(^^Constructed, "command must be an aggregate without bases or unions on Constructed"));
    CHECK(
        rejects_with(^^Uninitialized, "command requires value initialization and move construction on Uninitialized"));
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
        const clap::detail::schema command{^^Fields, strict};
        const auto &value = command.fields()[0];
        const auto &color = command.fields()[1];
        const auto &counter = command.fields()[2];
        const auto &number = command.fields()[3];
        const auto counter_names = command.bindings(counter);
        return value.on_repeat == clap::repeat_policy::last_wins && command.bindings(color).size() == 2 &&
               counter_names[0].action == clap::detail::binding_action::increment &&
               counter_names[1].action == clap::detail::binding_action::constant &&
               counter.on_repeat == clap::repeat_policy::last_wins &&
               number.on_repeat == clap::repeat_policy::last_wins;
    }();
    CHECK(correct);
    constexpr bool inverses = [] consteval {
        const clap::detail::schema command{^^Flags};
        const auto names = command.bindings(command.fields()[0]);
        return names.size() == 5 && names[3].name.view() == "no-color" && names[4].name.view() == "no-colour" &&
               names[3].action == clap::detail::binding_action::set_false &&
               !std::meta::extract<bool>(clap::detail::binding_constant(^^Flags::color, names[3])) &&
               names[4].action == clap::detail::binding_action::set_false &&
               !std::meta::extract<bool>(clap::detail::binding_constant(^^Flags::color, names[4])) &&
               names[2].is_short && names[2].name.view() == "C" &&
               names[2].action == clap::detail::binding_action::constant &&
               !std::meta::extract<bool>(clap::detail::binding_constant(^^Flags::color, names[2]));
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
        const clap::detail::schema command{^^Fields, options};
        const auto &input = command.fields()[0];
        const auto &color = command.fields()[1];
        const auto &value = command.fields()[2];
        return input.value_name.view().empty() && command.bindings(color).size() == 1 &&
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
    CHECK(rejects_with(^^InvalidName, R"(invalid long name "good\x00bad" on InvalidName.value)"));
    constexpr bool preserved = [] consteval {
        const clap::detail::schema command{^^Text};
        const auto &field = command.fields()[0];
        const auto &text = std::meta::extract<const char (&)[4]>(
            clap::detail::binding_constant(^^Text::value, command.bindings(field)[1]));
        return std::string_view{text, 4} == std::string_view{"a\0b", 4} && field.description.size > 50;
    }();
    CHECK(preserved);
}

TEST_CASE("positional multiarg validation", "[validation][positional]") {
    struct OkEmpty {};
    CHECK(accepts(^^OkEmpty));

    // clang-format off
    struct OkNoPositional {
        [[=clap::long_arg]] int a;
    };
    // clang-format on
    CHECK(accepts(^^OkNoPositional));

    struct OkNoMultiArg {
        int a;
    };
    CHECK(accepts(^^OkNoMultiArg));

    struct OkOnlyMultiArg {
        std::vector<int> a;
    };
    CHECK(accepts(^^OkOnlyMultiArg));

    struct OkLastMultiArg {
        int a;
        int b;
        std::vector<int> c;
    };
    CHECK(accepts(^^OkLastMultiArg));

    struct OkFixedSuffix {
        std::vector<int> a;
        int b;
    };
    CHECK(accepts(^^OkFixedSuffix));

    struct OptionalSuffix {
        std::vector<int> values;
        std::optional<int> tail;
    };
    CHECK_FALSE(accepts(^^OptionalSuffix));

    struct DefaultedSuffix {
        std::vector<int> values;
        int first;
        int second = 0;
    };
    CHECK_FALSE(accepts(^^DefaultedSuffix));

    struct OptionalPrefix {
        std::optional<int> prefix;
        std::vector<int> values;
        int tail;
    };
    CHECK_FALSE(accepts(^^OptionalPrefix));

    struct SecondVector {
        std::vector<int> values;
        int tail;
        std::vector<int> more;
    };
    CHECK_FALSE(accepts(^^SecondVector));

    struct ErrMoreThan1MultiArg {
        std::vector<int> a;
        std::vector<int> b;
    };
    CHECK_FALSE(accepts(^^ErrMoreThan1MultiArg));
}

TEST_CASE("optional positional validation", "[validation][optional]") {
    struct OkEmpty {};
    CHECK(accepts(^^OkEmpty));

    struct OkOnlyOptional {
        std::optional<int> i;
    };
    CHECK(accepts(^^OkOnlyOptional));

    struct OkOnlyRequired {
        int i;
    };
    CHECK(accepts(^^OkOnlyRequired));

    struct OkAfter {
        int i;
        int j{};
    };
    CHECK(accepts(^^OkAfter));

    struct Ok2After {
        int i;
        int j{};
        int k{};
    };
    CHECK(accepts(^^Ok2After));

    struct ErrOptionalFirst {
        int i{};
        int j;
    };
    CHECK_FALSE(accepts(^^ErrOptionalFirst));

    struct ErrOptionalInBetween {
        int i;
        int j{};
        int k;
    };
    CHECK_FALSE(accepts(^^ErrOptionalInBetween));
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
    struct WrongRaw { [[=clap::remainder]] int tail; };
    struct Child {};
    struct SelectorAfterVector {
        std::vector<int> values;
        int tail;
        [[=clap::subcommand]] std::variant<Child> command;
    };
    struct AfterRaw {
        [[=clap::remainder]] std::vector<int> values;
        int tail;
    };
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
    CHECK(schema_accepts<Raw, clap::settings{.help = false}>());
    CHECK_FALSE(schema_accepts<RawWithNames>());
    CHECK(schema_accepts<Prefix>());
    CHECK_FALSE(schema_accepts<VectorPrefix>());
    CHECK_FALSE(schema_accepts<WrongRaw>());
    CHECK_FALSE(schema_accepts<SelectorAfterVector>());
    CHECK_FALSE(schema_accepts<AfterRaw>());
    CHECK(schema_accepts<OptionalSelector>());
    CHECK_FALSE(schema_accepts<WrongMonostate>());
    CHECK_FALSE(schema_accepts<DuplicateMonostate>());
    CHECK_FALSE(schema_accepts<AfterSelector>());
    CHECK_FALSE(schema_accepts<DuplicateSelector>());
    constexpr bool optional = [] consteval { return !clap::detail::schema{^^OptionalSelector}.fields()[0].required; }();
    CHECK(optional);
}

TEST_CASE("remainder accepts vectors of supported scalar types without splitting", "[schema][remainder]") {
    CHECK(schema_accepts<RemainderField<std::vector<int>>>());
    CHECK(schema_accepts<RemainderField<std::vector<bool>>>());
    CHECK(schema_accepts<RemainderField<std::vector<Format>>>());
    CHECK(schema_accepts<RemainderField<std::vector<std::string_view>>>());
    CHECK(schema_accepts<RemainderField<std::vector<custom_schema::value>>>());
    CHECK(schema_accepts<RemainderField<std::vector<custom_schema::unassignable>>>());
    CHECK_FALSE(schema_accepts<RemainderField<std::string>>());
    CHECK_FALSE(schema_accepts<RemainderField<std::optional<int>>>());
    CHECK_FALSE(schema_accepts<RemainderField<std::vector<custom_schema::constructed>>>());
    CHECK_FALSE(schema_accepts<RemainderField<std::vector<const char *>>>());
    CHECK_FALSE(schema_accepts<RemainderField<std::vector<std::optional<int>>>>());
    CHECK_FALSE(schema_accepts<RemainderField<std::vector<std::vector<int>>>>());
    constexpr bool correct = [] consteval {
        constexpr clap::detail::schema command{^^RemainderField<std::vector<int>>,
                                               {
                                                   .delimiter = ":"}};
        const auto &field = command.fields()[0];
        return field.kind == clap::detail::field_kind::remainder &&
               field.shape == clap::detail::receiver_shape::collection &&
               std::same_as<clap::detail::field_value<RemainderField<std::vector<int>>, command.fields()[0]>, int> &&
               !field.required && field.delimiter.view().empty();
    }();
    CHECK(correct);
}

TEST_CASE("command and enumerator aliases replace inference unless requested", "[schema][aliases]") {
    // clang-format off
    struct [[=clap::command_name("remove"), =clap::command_name("rm")]] Remove {};
    struct [[=clap::command_name("remove")]] Other {};
    struct DuplicateCommands {
        [[=clap::subcommand]] std::variant<Remove, Other> command;
    };
    struct [[=clap::command_name("")]] EmptyName {};
    struct {} unnamed;
    enum class DuplicateText {
        A [[=clap::enum_name("same")]],
        B [[=clap::enum_name("same")]]
    };
    struct EnumField { DuplicateText value; };
    // clang-format on
    constexpr bool names = [] consteval {
        const clap::detail::schema command{^^Remove};
        const auto choices = clap::detail::enum_choices(^^Format).view();
        const auto json = choices[1].names.view();
        const auto yaml = choices[2].names.view();
        return command.names().size() == 2 && command.names()[0].view() == "remove" &&
               command.names()[1].view() == "rm" && json.size() == 2 && json[0].view() == "json" &&
               json[1].view() == "application/json" && yaml.size() == 1 && yaml[0].view() == "yaml";
    }();
    CHECK(names);
    CHECK_FALSE(schema_accepts<DuplicateCommands>());
    CHECK_FALSE(schema_accepts<EmptyName>());
    CHECK(rejects_with(^^decltype(unnamed), std::string("name cannot be inferred; provide an explicit name on ") +
                                                std::meta::display_string_of(^^decltype(unnamed))));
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
        const auto implicit = clap::detail::enum_choices(^^Implicit).view();
        const auto replacement = clap::detail::enum_choices(^^Replacement).view();
        return implicit[0].names.view().size() == 1 && implicit[0].names.view()[0].view() == "very-verbose" &&
               implicit[1].names.view().size() == 1 && implicit[1].names.view()[0].view() == "http-server" &&
               implicit[2].names.view().size() == 1 && implicit[2].names.view()[0].view() == "number-of-lines" &&
               implicit[3].names.view().size() == 1 && implicit[3].names.view()[0].view() == "one-two-three" &&
               replacement[0].names.view().size() == 1 && replacement[0].names.view()[0].view() == "one" &&
               replacement[1].names.view().size() == 2 && replacement[1].names.view()[0].view() == "second" &&
               replacement[1].names.view()[1].view() == "two";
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

TEST_CASE("settings validate help names and repetition policy", "[schema][settings]") {
    struct Empty {};
    CHECK(schema_accepts<Empty, clap::settings{.help = false, .help_names = {}}>());
    CHECK_FALSE(schema_accepts<Empty, clap::settings{.help_names = {}}>());
    CHECK(schema_accepts<Empty, clap::settings{.help_names = {clap::short_arg('1')}}>());
    CHECK(schema_accepts<Empty, clap::settings{.help_names = {clap::short_arg('?')}}>());
    CHECK_FALSE(schema_accepts<Empty, clap::settings{.help_names = {clap::short_arg('1'), clap::short_arg('1')}}>());
    CHECK_FALSE(schema_accepts<Empty, clap::settings{.help = false,
                                                     .help_names = {clap::short_arg('1'), clap::short_arg('1')}}>());
    CHECK_FALSE(schema_accepts<Empty, clap::settings{.help_names = {clap::long_arg("bad/name")}}>());
    CHECK(rejects_with(^^Empty, "invalid repetition policy on settings::on_repeat",
                       {
                           .on_repeat = static_cast<clap::repeat_policy>(42)}));
    struct Invalid {
        [[ = clap::long_arg, = clap::on_repeat(static_cast<clap::repeat_policy>(42)) ]] int number;
    };
    CHECK(rejects_with(^^Invalid, "invalid repetition policy on Invalid.number"));
}
