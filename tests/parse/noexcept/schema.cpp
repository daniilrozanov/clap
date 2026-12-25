#include <clap/parse.h>

#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>

#include <cstdint>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace custom_noexcept {
struct scanner_exception {};
struct conversion_exception {};

template <bool Nothrow>
struct choice {
    int selected = 0;
    choice() = default;
    choice(long) noexcept(Nothrow) : selected(1) {
        if constexpr (!Nothrow)
            throw conversion_exception{};
    }
    explicit choice(int) noexcept(!Nothrow) : selected(2) {}
};

struct overloaded {
    std::string_view text;
};

enum class format : std::uint8_t {
    pdf
};

template <bool Nothrow>
struct value {
    int data;
    bool operator==(const value &) const = default;
};
} // namespace custom_noexcept

template <>
struct clap::scanner<custom_noexcept::overloaded> {
    using result = std::expected<custom_noexcept::overloaded, clap::scan_error>;
    static result scan(std::string_view &);
    static result scan(const volatile std::string_view &);
    static result scan(std::string_view text) noexcept { return custom_noexcept::overloaded{text}; }
};

template <bool Nothrow>
struct clap::scanner<custom_noexcept::choice<Nothrow>> {
    static std::expected<custom_noexcept::choice<Nothrow>, clap::scan_error> scan(std::string_view);
};

template <>
struct clap::scanner<custom_noexcept::format> {
    static std::expected<custom_noexcept::format, clap::scan_error> scan(std::string_view) {
        throw custom_noexcept::scanner_exception{};
    }
};

template <bool Nothrow>
struct clap::scanner<custom_noexcept::value<Nothrow>> {
    static std::expected<custom_noexcept::value<Nothrow>, clap::scan_error>
    scan(std::string_view text) noexcept(Nothrow) {
        if constexpr (!Nothrow)
            if (text == "throw")
                throw custom_noexcept::scanner_exception{};
        auto value = clap::scanner<int>::scan(text);
        if (!value)
            return std::unexpected(value.error());
        return custom_noexcept::value<Nothrow>{*value};
    }
};

namespace {
using nothrow_value = custom_noexcept::value<true>;
using throwing_value = custom_noexcept::value<false>;

template <typename Args, bool Expected, clap::settings Options = clap::settings{}>
void specification() {
    STATIC_REQUIRE(clap::nothrow_parseable<Args, Options> == Expected);
    STATIC_REQUIRE(noexcept(clap::parse<Args, Options>(0, static_cast<const char *const *>(nullptr))) == Expected);
}

template <typename Args, clap::settings Options = clap::settings{}, typename Check>
void inspect(std::initializer_list<std::string_view> arguments, Check check) {
    parse_test::argv_input input(arguments);
    check([&] { return clap::parse<Args, Options>(input.argc(), input.argv()); });
}

template <typename Args, clap::settings Options = clap::settings{}, typename Check>
void success(std::initializer_list<std::string_view> arguments, Check check) {
    inspect<Args, Options>(arguments, [&](auto parse) {
        auto result = parse();
        REQUIRE(result);
        REQUIRE(std::holds_alternative<Args>(*result));
        check(std::get<Args>(*result));
    });
}

struct initializer_error {};

int initialize(bool fail) {
    if (fail)
        throw initializer_error{};
    return 7;
}

template <typename Args>
void throws(std::initializer_list<std::string_view> arguments) {
    inspect<Args>(arguments, [](auto parse) { REQUIRE_THROWS_AS(parse(), initializer_error); });
}

enum class mode : unsigned {
    ready
};

template <typename T>
constexpr T scalar_value() {
    if constexpr (std::is_same_v<T, char>)
        return '3';
    else if constexpr (std::is_same_v<T, bool>)
        return true;
    else if constexpr (std::is_same_v<T, mode>)
        return mode::ready;
    else
        return T{3};
}

template <typename T>
constexpr std::string_view scalar_text() {
    if constexpr (std::is_same_v<T, bool>)
        return "true";
    else if constexpr (std::is_same_v<T, mode>)
        return "ready";
    else
        return "3";
}

struct empty {};

struct[[= clap::command_name("leaf")]] leaf {
    [[= clap::long_arg]] int value = 0;
};

struct[[= clap::command_name("branch")]] branch {
    [[= clap::subcommand]] std::variant<leaf> command;
};

struct[[= clap::command_name("safe")]] safe {};

struct[[= clap::command_name("throwing")]] throwing_child {
    int value = initialize(true);
};

struct[[= clap::command_name("nested")]] throwing_branch {
    [[= clap::subcommand]] std::variant<std::monostate, throwing_child> command;
};

template <typename T>
struct positional_vector {
    std::vector<T> values;
};

template <typename T>
struct named_vector {
    [[= clap::long_arg]] std::vector<T> values;
};

template <typename T>
struct[[= clap::command_name("allocating")]] allocating_child {
    T value;
};

template <typename T>
struct allocating_commands {
    [[= clap::subcommand]] std::variant<std::monostate, safe, allocating_child<T>> command;
};

// GCC ICEs when settings template arguments are local to a template test.
constexpr clap::settings negative_names{.negative_names = true};
} // namespace

TEST_CASE("empty schemas are nothrow parseable", "[parse][noexcept]") {
    specification<empty, true>();
    success<empty>({"app"}, [](const auto &) {});
}

TEMPLATE_TEST_CASE("builtin scalar schemas are nothrow parseable", "[parse][noexcept]", short, unsigned short, int,
                   unsigned, long, unsigned long, long long, unsigned long long, signed char, unsigned char, float,
                   double, long double, char, bool, mode, nothrow_value) {
    struct args {
        TestType value;
    };
    specification<args, true>();
    success<args>({"app", scalar_text<TestType>()},
                  [](const auto &actual) { CHECK(actual.value == scalar_value<TestType>()); });
}

TEMPLATE_TEST_CASE("optional builtin scalar schemas are nothrow parseable", "[parse][noexcept]", short, unsigned short,
                   int, unsigned, long, unsigned long, long long, unsigned long long, signed char, unsigned char, float,
                   double, long double, char, bool, mode, nothrow_value) {
    struct args {
        std::optional<TestType> value;
    };
    specification<args, true>();
    success<args>({"app"}, [](const auto &actual) { CHECK_FALSE(actual.value); });
    success<args>({"app", scalar_text<TestType>()}, [](const auto &actual) {
        REQUIRE(actual.value);
        CHECK(*actual.value == scalar_value<TestType>());
    });
}

TEST_CASE("scanner noexcept follows the overload used for a temporary view", "[parse][noexcept]") {
    struct args {
        custom_noexcept::overloaded value;
    };
    specification<args, true>();
    success<args>({"app", "text"}, [](const auto &actual) { CHECK(actual.value.text == "text"); });
}

TEMPLATE_TEST_CASE("named flags with negative names are nothrow parseable", "[parse][noexcept]", bool,
                   std::optional<bool>) {
    struct args {
        [[= clap::long_arg]] TestType color;
    };
    specification<args, true, negative_names>();
    success<args, negative_names>({"app"}, [](const auto &actual) { CHECK_FALSE(actual.color); });
    success<args, negative_names>({"app", "--color"}, [](const auto &actual) { CHECK(actual.color == true); });
    success<args, negative_names>({"app", "--color", "--no-color"},
                                  [](const auto &actual) { CHECK(actual.color == false); });
}

TEST_CASE("constant actions use the implicit constructor and its exception specification", "[parse][noexcept]") {
    struct safe {
        [[= clap::long_arg("preset", 7)]] custom_noexcept::choice<true> value;
    };
    struct throwing {
        [[= clap::long_arg("preset", 7)]] custom_noexcept::choice<false> value;
    };
    specification<safe, true>();
    specification<throwing, false>();
    success<safe>({"app", "--preset"}, [](const safe &actual) { CHECK(actual.value.selected == 1); });
    inspect<throwing>({"app", "--preset"},
                      [](auto parse) { CHECK_THROWS_AS(parse(), custom_noexcept::conversion_exception); });
}

TEST_CASE("counter reset increment and constant actions are nothrow parseable", "[parse][noexcept]") {
    struct args {
        [[ = clap::short_arg('v'), = clap::long_arg("quiet", 0), = clap::count ]] unsigned count = 9;
    };
    specification<args, true>();
    success<args>({"app"}, [](const auto &actual) { CHECK(actual.count == 0); });
    success<args>({"app", "-vv", "--quiet", "-v"}, [](const auto &actual) { CHECK(actual.count == 1); });
}

TEMPLATE_TEST_CASE("numeric and enum constant-only schemas are nothrow parseable", "[parse][noexcept]", short,
                   unsigned short, int, unsigned, long, unsigned long, long long, unsigned long long, signed char,
                   unsigned char, float, double, long double, char, bool, mode) {
    constexpr auto value = scalar_value<TestType>();
    struct args {
        [[= clap::long_arg("preset", value)]] TestType scalar;
        [[= clap::long_arg("optional", value)]] std::optional<TestType> optional;
    };
    specification<args, true>();
    success<args>({"app", "--preset", "--optional"}, [](const auto &actual) {
        CHECK(actual.scalar == scalar_value<TestType>());
        REQUIRE(actual.optional);
        CHECK(*actual.optional == scalar_value<TestType>());
    });
}

TEST_CASE("only value-taking aliases of enum flags depend on the scanner", "[parse][noexcept][enum]") {
    using custom_noexcept::format;
    struct flags {
        [[= clap::enum_flags]] format output;
    };
    struct mixed {
        [[ = clap::enum_flags, = clap::short_arg('f') ]] format output;
    };
    specification<flags, true>();
    specification<mixed, false>();
    success<mixed>({"app", "--pdf"}, [](const auto &actual) { CHECK(actual.output == format::pdf); });
    inspect<mixed>({"app", "-fpdf"},
                   [](auto parse) { REQUIRE_THROWS_AS(parse(), custom_noexcept::scanner_exception); });
}

TEST_CASE("nothrow default member initializers retain a nothrow specification", "[parse][noexcept]") {
    struct args {
        int value = []() noexcept { return 7; }();
    };
    specification<args, true>();
    success<args>({"app"}, [](const auto &actual) { CHECK(actual.value == 7); });
}

TEST_CASE("required nested commands are nothrow when every child is nothrow", "[parse][noexcept]") {
    struct required_commands {
        [[= clap::subcommand]] std::variant<branch> command;
    };
    using args = required_commands;
    specification<args, true>();
    success<args>({"app", "branch", "leaf", "--value", "3"}, [](const auto &actual) {
        CHECK(std::get<leaf>(std::get<branch>(actual.command).command).value == 3);
    });
}

TEST_CASE("optional nested commands are nothrow when every child is nothrow", "[parse][noexcept]") {
    struct optional_commands {
        [[= clap::subcommand]] std::variant<std::monostate, branch> command;
    };
    using args = optional_commands;
    specification<args, true>();
    success<args>({"app"}, [](const auto &actual) { CHECK(std::holds_alternative<std::monostate>(actual.command)); });
    success<args>({"app", "branch", "leaf", "--value", "3"}, [](const auto &actual) {
        CHECK(std::get<leaf>(std::get<branch>(actual.command).command).value == 3);
    });
}

TEST_CASE("help and repetition settings preserve nothrow parsing", "[parse][noexcept]") {
    struct args {
        [[= clap::long_arg]] int value = 0;
    };
    constexpr clap::settings disabled{.help = false};
    constexpr clap::settings strict{
        .on_repeat = clap::repeat_policy::error, .negative_names = true, .help_names = {clap::long_arg("usage")}};
    specification<args, true>();
    specification<args, true, disabled>();
    specification<args, true, strict>();
    success<args>({"app", "--value", "1", "--value", "2"}, [](const auto &actual) { CHECK(actual.value == 2); });
    inspect<args, disabled>({"app", "--help"}, [](auto parse) {
        const auto result = parse();
        REQUIRE_FALSE(result);
        CHECK(result.error().code() == clap::parse_errc::unknown_option);
    });
    inspect<args, strict>({"app", "--usage"}, [](auto parse) {
        const auto result = parse();
        REQUIRE(result);
        CHECK(std::holds_alternative<clap::help_request>(*result));
    });
    inspect<args, strict>({"app", "--value", "1", "--value", "2"}, [](auto parse) {
        const auto result = parse();
        REQUIRE_FALSE(result);
        CHECK(result.error().code() == clap::parse_errc::repeated_argument);
    });
}

TEST_CASE("deleted whole aggregate assignment does not prevent nothrow parsing", "[parse][noexcept]") {
    struct args {
        int value;
        args &operator=(const args &) = delete;
    };
    STATIC_REQUIRE_FALSE(std::is_copy_assignable_v<args>);
    specification<args, true>();
    success<args>({"app", "3"}, [](const auto &actual) { CHECK(actual.value == 3); });
}

TEST_CASE("copy fallback during whole result movement remains nothrow", "[parse][noexcept]") {
    struct args {
        int value;
        ~args() noexcept = default;
    };
    STATIC_REQUIRE(std::is_nothrow_copy_constructible_v<args>);
    STATIC_REQUIRE(std::is_nothrow_move_constructible_v<clap::parse_result<args>>);
    specification<args, true>();
    inspect<args>({"app", "3"}, [](auto parse) {
        auto result = parse();
        auto moved = std::move(result);
        REQUIRE(moved);
        REQUIRE(std::holds_alternative<args>(*moved));
        CHECK(std::get<args>(*moved).value == 3);
    });
}

TEMPLATE_TEST_CASE("potentially throwing scanners affect scalar and optional schemas", "[parse][noexcept]", std::string,
                   std::optional<std::string>, throwing_value, std::optional<throwing_value>) {
    struct args {
        TestType value;
    };
    STATIC_REQUIRE(std::is_nothrow_default_constructible_v<args>);
    specification<args, false>();
    if constexpr (std::same_as<TestType, throwing_value> || std::same_as<TestType, std::optional<throwing_value>>)
        success<args>({"app", "3"}, [](const auto &actual) { CHECK(actual.value == throwing_value{3}); });
    else
        success<args>({"app", "text"}, [](const auto &actual) { CHECK(actual.value == "text"); });
}

TEMPLATE_TEST_CASE("positional vectors are potentially throwing", "[parse][noexcept]", int, bool, std::string,
                   nothrow_value, throwing_value) {
    using args = positional_vector<TestType>;
    specification<args, false>();
    constexpr std::string_view text = [] {
        if constexpr (std::is_same_v<TestType, std::string>)
            return std::string_view{"text"};
        else
            return scalar_text<TestType>();
    }();
    success<args>({"app", text, text}, [](const auto &actual) {
        REQUIRE(actual.values.size() == 2);
        if constexpr (std::is_same_v<TestType, std::string>)
            CHECK(actual.values == std::vector<std::string>{"text", "text"});
        else {
            CHECK(actual.values[0] == scalar_value<TestType>());
            CHECK(actual.values[1] == scalar_value<TestType>());
        }
    });
}

TEMPLATE_TEST_CASE("named vectors are potentially throwing", "[parse][noexcept]", int, std::string, nothrow_value,
                   throwing_value) {
    using args = named_vector<TestType>;
    specification<args, false>();
    constexpr std::string_view text = [] {
        if constexpr (std::is_same_v<TestType, std::string>)
            return std::string_view{"text"};
        else
            return scalar_text<TestType>();
    }();
    success<args>({"app", "--values", text}, [](const auto &actual) {
        REQUIRE(actual.values.size() == 1);
        if constexpr (std::is_same_v<TestType, std::string>)
            CHECK(actual.values.front() == "text");
        else
            CHECK(actual.values.front() == scalar_value<TestType>());
    });
}

TEMPLATE_TEST_CASE("remainder vectors are potentially throwing", "[parse][noexcept]", std::string, std::string_view,
                   int, bool, mode, nothrow_value, throwing_value) {
    struct args {
        [[= clap::remainder]] std::vector<TestType> values;
    };
    specification<args, false>();
    if constexpr (std::same_as<TestType, std::string> || std::same_as<TestType, std::string_view>) {
        success<args>({"app", "--help", "--"},
                      [](const auto &actual) { CHECK(actual.values == std::vector<TestType>{"--help", "--"}); });
    } else {
        success<args>({"app", scalar_text<TestType>(), scalar_text<TestType>()}, [](const auto &actual) {
            CHECK(actual.values == std::vector<TestType>{scalar_value<TestType>(), scalar_value<TestType>()});
        });
    }
}

TEST_CASE("only the final receiver scans pending positionals", "[parse][noexcept][collection]") {
    struct suffix {
        std::vector<std::string> values;
        throwing_value last;
    };
    success<suffix>({"app", "throw", "3"},
                    [](const auto &actual) { CHECK(actual.values == std::vector<std::string>{"throw"}); });
    inspect<suffix>({"app", "throw"}, [](auto parse) { CHECK_THROWS_AS(parse(), custom_noexcept::scanner_exception); });
    parse_test::help<suffix>({"app", "throw", "--help"});

    struct sources {
        std::vector<throwing_value> values;
        std::string last;
    };
    success<sources>({"app", "throw"}, [](const auto &actual) { CHECK(actual.last == "throw"); });
    inspect<sources>({"app", "throw", "1,2", "--help"},
                     [](auto parse) { CHECK_THROWS_AS(parse(), custom_noexcept::scanner_exception); });
}

TEST_CASE("remainder scanner exceptions propagate", "[parse][noexcept][remainder]") {
    struct args {
        [[= clap::remainder]] std::vector<throwing_value> values;
    };
    specification<args, false>();
    inspect<args>({"app", "3", "throw", "--help"},
                  [](auto parse) { CHECK_THROWS_AS(parse(), custom_noexcept::scanner_exception); });
}

TEMPLATE_TEST_CASE("constant-only string schemas remain potentially throwing", "[parse][noexcept]", std::string,
                   std::optional<std::string>) {
    struct args {
        [[= clap::long_arg("preset", "constant text")]] TestType value;
    };
    specification<args, false>();
    success<args>({"app", "--preset"}, [](const auto &actual) { CHECK(actual.value == "constant text"); });
}

TEST_CASE("potentially throwing int initialization makes parsing potentially throwing", "[parse][noexcept]") {
    struct args {
        int value = initialize(false);
    };
    STATIC_REQUIRE_FALSE(std::is_nothrow_default_constructible_v<args>);
    specification<args, false>();
    success<args>({"app"}, [](const auto &actual) { CHECK(actual.value == 7); });
}

TEST_CASE("initialization exceptions propagate before ordinary parsing and help", "[parse][noexcept]") {
    struct args {
        int value = initialize(true);
    };
    specification<args, false>();
    throws<args>({"app", "3"});
    throws<args>({"app", "--help"});
}

TEST_CASE("counter initialization exceptions propagate before reset", "[parse][noexcept]") {
    struct args {
        [[ = clap::short_arg('v'), = clap::count ]] int value = initialize(true);
    };
    specification<args, false>();
    throws<args>({"app", "-v"});
    throws<args>({"app", "--help"});
}

TEST_CASE("later required children affect noexcept even when unselected", "[parse][noexcept]") {
    struct required_throwing_commands {
        [[= clap::subcommand]] std::variant<safe, throwing_child> command;
    };
    using args = required_throwing_commands;
    STATIC_REQUIRE(std::is_nothrow_default_constructible_v<args>);
    specification<args, false>();
    success<args>({"app", "safe"}, [](const auto &actual) { CHECK(std::holds_alternative<safe>(actual.command)); });
    throws<args>({"app", "throwing"});
    throws<args>({"app", "throwing", "--help"});
}

TEST_CASE("later optional children affect noexcept even with monostate initially active", "[parse][noexcept]") {
    struct optional_throwing_commands {
        [[= clap::subcommand]] std::variant<std::monostate, safe, throwing_child> command;
    };
    using args = optional_throwing_commands;
    STATIC_REQUIRE(std::is_nothrow_default_constructible_v<args>);
    specification<args, false>();
    success<args>({"app"}, [](const auto &actual) { CHECK(std::holds_alternative<std::monostate>(actual.command)); });
    success<args>({"app", "safe"}, [](const auto &actual) { CHECK(std::holds_alternative<safe>(actual.command)); });
    throws<args>({"app", "throwing"});
}

TEST_CASE("nested throwing children affect noexcept without throwing at root construction", "[parse][noexcept]") {
    struct nested_throwing_commands {
        [[= clap::subcommand]] std::variant<std::monostate, throwing_branch> command;
    };
    using args = nested_throwing_commands;
    STATIC_REQUIRE(std::is_nothrow_default_constructible_v<args>);
    specification<args, false>();
    success<args>({"app", "nested"}, [](const auto &actual) {
        CHECK(std::holds_alternative<std::monostate>(std::get<throwing_branch>(actual.command).command));
    });
    throws<args>({"app", "nested", "throwing"});
    throws<args>({"app", "nested", "throwing", "--help"});
}

TEMPLATE_TEST_CASE("unused allocating children still make parsing potentially throwing", "[parse][noexcept]",
                   std::string, std::vector<int>) {
    using args = allocating_commands<TestType>;
    STATIC_REQUIRE(std::is_nothrow_default_constructible_v<args>);
    specification<args, false>();
    success<args>({"app"}, [](const auto &actual) { CHECK(std::holds_alternative<std::monostate>(actual.command)); });
    success<args>({"app", "safe"}, [](const auto &actual) { CHECK(std::holds_alternative<safe>(actual.command)); });
}

TEST_CASE("potentially throwing aggregate destruction prevents nothrow parsing", "[parse][noexcept]") {
    struct args {
        int value = 7;
        ~args() noexcept(false) {}
    };
    STATIC_REQUIRE_FALSE(std::is_nothrow_destructible_v<args>);
    specification<args, false>();
    success<args>({"app"}, [](const auto &actual) { CHECK(actual.value == 7); });
}

TEST_CASE("flatten exception analysis follows nested leaf operations and actual initialization",
          "[parse][noexcept][flatten]") {
    struct leaves {
        [[ = clap::long_arg, = clap::long_arg("preset", 4) ]] int number = 1;
        [[= clap::long_arg]] nothrow_value custom = {2};
    };
    struct bundle {
        [[= clap::flatten]] leaves nested;
    };
    struct safe_args {
        [[= clap::flatten]] bundle nested;
    };
    specification<safe_args, true>();
    success<safe_args>({"app", "--preset", "--custom=3"}, [](const auto &actual) {
        CHECK(actual.nested.nested.number == 4);
        CHECK(actual.nested.nested.custom.data == 3);
    });
    struct conversion {
        [[= clap::long_arg]] throwing_value custom;
    };
    struct throwing_args {
        [[= clap::flatten]] conversion nested;
    };
    specification<throwing_args, false>();
    inspect<throwing_args>({"app", "--custom=throw"},
                           [](auto parse) { CHECK_THROWS_AS(parse(), custom_noexcept::scanner_exception); });
    struct initialized {
        [[= clap::flatten]] leaves nested = {initialize(true), {2}};
    };
    specification<initialized, false>();
    throws<initialized>({"app", "--help"});
    struct would_throw {
        int number = initialize(true);
    };
    struct overridden {
        [[= clap::flatten]] would_throw nested = {7};
    };
    specification<overridden, true>();
    success<overridden>({"app"}, [](const auto &actual) { CHECK(actual.nested.number == 7); });
    struct selectable {
        [[= clap::subcommand]] std::variant<std::monostate, safe_args, throwing_args> command;
    };
    struct root {
        [[= clap::flatten]] selectable nested;
    };
    specification<root, false>();
    success<root>({"app"},
                  [](const auto &actual) { CHECK(std::holds_alternative<std::monostate>(actual.nested.command)); });
}
