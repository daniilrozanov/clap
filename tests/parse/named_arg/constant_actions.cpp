#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <limits>
#include <optional>
#include <type_traits>

namespace {
template <typename Source>
struct destination {
    std::string_view text;
    destination() = default;
    destination(Source source) noexcept : text(source) {}
};
} // namespace

template <typename Source>
struct clap::scanner<destination<Source>> {
    static std::expected<destination<Source>, clap::scan_error> scan(std::string_view);
};

namespace {
struct Args {
    static constexpr int ignored = 0;
    [[ = 17, = clap::long_arg("value"), = clap::long_arg("default", 4), = 23, = clap::short_arg('z', 0) ]] int value;
    bool operator==(const Args &) const = default;
};
struct Constant {
    [[= clap::long_arg("preset", std::string{"x\0y", 3})]] std::optional<std::string> value;
};
} // namespace
TEST_CASE("constant and value aliases execute in order", "[parse][constant]") {
    STATIC_REQUIRE(noexcept(clap::parse<Args>(0, nullptr)));
    parse_test::success(Args{4}, {"app", "--default"});
    parse_test::success(Args{0}, {"app", "-z"});
    parse_test::success(Args{4}, {"app", "--value", "3", "--default"});
    parse_test::success(Args{3}, {"app", "--default", "--value", "3"});
}

TEST_CASE("path constants and scanned paths share an output field", "[parse][constant]") {
    struct pack {
        [[ = clap::long_arg, = clap::long_arg("stdout", "-"),
           = clap::short_arg('s', std::string_view{"out"}) ]] std::filesystem::path output;
        bool operator==(const pack &) const = default;
    };
    parse_test::success(pack{"-"}, {"app", "--stdout"});
    parse_test::success(pack{"out"}, {"app", "--output", "-", "-s"});
    parse_test::success(pack{"file"}, {"app", "--stdout", "--output", "file"});
}

TEST_CASE("path constants use the source type's effective range", "[parse][constant]") {
    struct args {
        [[= clap::short_arg('a', "x\0y")]] std::filesystem::path array;
        [[= clap::short_arg('v', std::string_view{"x\0y", 3})]] std::filesystem::path view;
    };
    STATIC_REQUIRE_FALSE(noexcept(clap::parse<args>(0, nullptr)));
    parse_test::inspect<args>({"app", "-av"}, [](const args &actual) {
        CHECK(actual.array.native() == std::filesystem::path{"x"}.native());
        CHECK(actual.view.native() == std::filesystem::path{std::string_view{"x\0y", 3}}.native());
    });
}

TEST_CASE("custom constant constructors receive the declared source without scanning", "[parse][constant]") {
    constexpr const char *pointer = "ptr";
    struct args {
        [[= clap::long_arg("array", "abc")]] destination<const char (&)[4]> array;
        [[= clap::long_arg("pointer", pointer)]] destination<const char *> ptr;
        [[= clap::long_arg("view", std::string_view{"x\0y", 3})]] std::optional<destination<std::string_view>> view;
    };
    STATIC_REQUIRE(noexcept(clap::parse<args>(0, nullptr)));
    parse_test::inspect<args>({"app", "--array", "--pointer", "--view"}, [](const args &actual) {
        CHECK(actual.array.text == "abc");
        CHECK(actual.ptr.text == "ptr");
        REQUIRE(actual.view);
        CHECK(actual.view->text == std::string_view{"x\0y", 3});
    });
}

TEST_CASE("view-like typed constants keep their own conversions", "[parse][constant]") {
    struct preset {
        constexpr operator std::string_view() const noexcept { return "view"; }
        operator int() const noexcept { return 7; }
        operator std::string() const { return "owned"; }
    };
    struct args {
        [[= clap::short_arg('i', preset{})]] int number;
        [[= clap::short_arg('s', preset{})]] std::string text;
        bool operator==(const args &) const = default;
    };
    parse_test::success(args{7, "owned"}, {"app", "-is"});
}

TEST_CASE("constant aliases are required zero-value actions", "[parse][constant]") {
    SECTION("absent") {
        parse_test::error<Args>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt, "value");
    }
    SECTION("attached value") {
        parse_test::error<Args>({"app", "--default=1"}, clap::parse_errc::unexpected_value, 1, "default");
    }
    SECTION("next token") {
        parse_test::error<Args>({"app", "--default", "extra"}, clap::parse_errc::unexpected_argument, 2, "extra");
    }
}

TEST_CASE("same-named local arguments recover their own constants", "[parse][constant]") {
    {
        struct Local {
            [[= clap::long_arg("preset", 11)]] std::optional<int> value;
            bool operator==(const Local &) const = default;
        };
        STATIC_REQUIRE(noexcept(clap::parse<Local>(0, nullptr)));
        parse_test::success(Local{11}, {"app", "--preset"});
    }
    {
        struct Local {
            [[= clap::long_arg("preset", 42)]] std::optional<int> value;
            bool operator==(const Local &) const = default;
        };
        STATIC_REQUIRE(noexcept(clap::parse<Local>(0, nullptr)));
        parse_test::success(Local{42}, {"app", "--preset"});
    }
}

TEST_CASE("constant-only fields still require an occurrence", "[parse][constant]") {
    struct Only {
        [[= clap::long_arg("preset", 4)]] int value;
        bool operator==(const Only &) const = default;
    };
    parse_test::success(Only{4}, {"app", "--preset"});
    parse_test::error<Only>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt, "preset");
}

TEST_CASE("enum_flags alone requires a selection and leaves the next token positional", "[parse][constant][enum]") {
    enum class format : std::uint8_t {
        plain_text,
        html,
        epub
    };
    struct args {
        [[= clap::enum_flags]] format output;
        unsigned book;
        bool operator==(const args &) const = default;
    };
    parse_test::success(args{format::plain_text, 7}, {"press", "--plain-text", "7"});
    parse_test::success(args{format::epub, 7}, {"press", "7", "--html", "--epub"});
    parse_test::error<args>({"press", "7"}, clap::parse_errc::missing_required_argument, std::nullopt, "output");
    parse_test::error<args>({"press", "--output", "html", "7"}, clap::parse_errc::unknown_option, 1, "--output");
    parse_test::error<args>({"press", "--html=epub", "7"}, clap::parse_errc::unexpected_value, 1, "html");
}

TEST_CASE("enum_flags binds each enumerator even when values coincide", "[parse][constant][enum]") {
    enum class mode : std::uint64_t {
        low,
        high = std::numeric_limits<std::uint64_t>::max(),
        maximum = high
    };
    struct args {
        [[= clap::enum_flags]] std::optional<mode> selection;
        bool operator==(const args &) const = default;
    };
    parse_test::success(args{}, {"app"});
    parse_test::success(args{mode::high}, {"app", "--high"});
    parse_test::success(args{mode::maximum}, {"app", "--maximum"});
    parse_test::error<args, clap::settings{.on_repeat = clap::repeat_policy::error}>(
        {"app", "--high", "--maximum"}, clap::parse_errc::repeated_argument, 2, "maximum");
}

TEST_CASE("enum_flags uses only the first alias while value options scan every alias", "[parse][constant][enum]") {
    enum class format : std::uint8_t {
        text,
        json[[ = clap::enum_name, = clap::enum_name("application/json") ]],
        html[[ = clap::enum_name("web"), = clap::enum_name("page") ]]
    };
    struct args {
        [[
            = clap::short_arg('f'), = clap::long_arg, = clap::enum_flags, = clap::long_arg("document", format::html),
            = clap::on_repeat(clap::repeat_policy::error)
        ]] format output = format::text;
        bool operator==(const args &) const = default;
    };
    parse_test::success(args{format::text}, {"app"});
    parse_test::success(args{format::json}, {"app", "--json"});
    parse_test::success(args{format::html}, {"app", "--web"});
    parse_test::success(args{format::html}, {"app", "--document"});
    parse_test::success(args{format::json}, {"app", "--output", "application/json"});
    parse_test::success(args{format::html}, {"app", "-fpage"});
    parse_test::error<args>({"app", "--html"}, clap::parse_errc::unknown_option, 1, "--html");
    parse_test::error<args>({"app", "--page"}, clap::parse_errc::unknown_option, 1, "--page");
    parse_test::error<args>({"app", "--document", "--web"}, clap::parse_errc::repeated_argument, 2, "web");
    parse_test::error<args>({"app", "--web", "--output=bad"}, clap::parse_errc::repeated_argument, 2, "output");
}

TEST_CASE("a generated flag and a value-taking long option can each replace the other", "[parse][constant][enum]") {
    enum class format : std::uint8_t {
        pdf,
        html
    };
    struct args {
        [[ = clap::enum_flags, = clap::long_arg ]] format output;
        bool operator==(const args &) const = default;
    };
    parse_test::success(args{format::html}, {"app", "--output=pdf", "--html"});
    parse_test::success(args{format::pdf}, {"app", "--html", "--output", "pdf"});
    parse_test::error<args>({"app", "--output", "--html"}, clap::parse_errc::invalid_value, 2, "output");
}

TEST_CASE("typed constants engage optional storage without text conversion", "[parse][constant]") {
    enum class Format {
        Text,
        Json[[= clap::enum_name("application/json")]]
    };
    struct Constants {
        [[= clap::long_arg("number", 3)]] double number = 0;
        [[= clap::short_arg('j', Format::Json)]] std::optional<Format> format;
        [[= clap::long_arg("text", "result.txt")]] std::string text = "";
        bool operator==(const Constants &) const = default;
    };
    parse_test::success(Constants{3.0, Format::Json, "result.txt"}, {"app", "--number", "-j", "--text"});
}

TEST_CASE("constant strings have independent mutable storage", "[parse][constant]") {
    struct Text {
        [[= clap::long_arg("preset", "constant text")]] std::string value;
    };
    parse_test::argv_input input{"app", "--preset"};
    auto first = clap::parse<Text>(input.argc(), input.argv());
    REQUIRE(first);
    REQUIRE(std::holds_alternative<Text>(*first));
    CHECK(std::get<Text>(*first).value == "constant text");
    std::get<Text>(*first).value[0] = 'X';
    parse_test::inspect<Text>({"app", "--preset"}, [](const auto &actual) { CHECK(actual.value == "constant text"); });
}

TEMPLATE_TEST_CASE("constant actions support scalar and optional builtin receivers", "[parse][constant]", short,
                   unsigned short, int, unsigned, long, unsigned long, long long, unsigned long long, signed char,
                   unsigned char, float, double, long double, char, bool, std::string, std::string_view) {
    using T = TestType;
    constexpr auto value = [] {
        if constexpr (std::is_same_v<T, std::string> || std::is_same_v<T, std::string_view>)
            return "constant text";
        else if constexpr (std::is_same_v<T, char>)
            return 'x';
        else if constexpr (std::is_same_v<T, bool>)
            return true;
        else
            return T{3};
    }();
    struct ScalarConstant {
        [[= clap::long_arg("preset", value)]] T target;
        bool operator==(const ScalarConstant &) const = default;
    };
    struct OptionalConstant {
        [[= clap::long_arg("preset", value)]] std::optional<T> target;
        bool operator==(const OptionalConstant &) const = default;
    };
    parse_test::success(ScalarConstant{T{value}}, {"app", "--preset"});
    parse_test::success(OptionalConstant{T{value}}, {"app", "--preset"});
}

TEST_CASE("sized constant string views preserve static text and embedded nul", "[parse][constant][string_view]") {
    struct args {
        [[ = clap::long_arg, = clap::long_arg("preset", std::string_view{"x\0y", 3}) ]] std::string_view value;
        [[= clap::long_arg("empty", std::string_view{})]] std::optional<std::string_view> empty;
    };
    STATIC_REQUIRE(noexcept(clap::parse<args>(0, nullptr)));
    auto result = [] {
        parse_test::argv_input input{"app", "--value", "temporary", "--preset", "--empty"};
        return clap::parse<args>(input.argc(), input.argv());
    }();
    REQUIRE(result);
    REQUIRE(std::holds_alternative<args>(*result));
    const auto &actual = std::get<args>(*result);
    CHECK(actual.value == std::string_view{"x\0y", 3});
    REQUIRE(actual.empty);
    CHECK(actual.empty->empty());
}

TEST_CASE("string and view constants follow the source type's length", "[parse][constant]") {
    struct args {
        [[= clap::short_arg('a', "x\0y")]] std::string text;
        [[= clap::short_arg('b', "x\0y")]] std::string_view view;
        [[= clap::short_arg('c', std::string{"x\0y", 3})]] std::string_view owned_source;
    };
    parse_test::inspect<args>({"app", "-abc"}, [](const args &actual) {
        CHECK(actual.text == "x");
        CHECK(actual.view == "x");
        CHECK(actual.owned_source == std::string_view{"x\0y", 3});
    });
}

TEST_CASE("sized string constants preserve embedded nul in independent optional storage", "[parse][constant]") {
    const std::string expected{"x\0y", 3};
    parse_test::inspect<Constant>({"app", "--preset"}, [&](const Constant &actual) {
        REQUIRE(actual.value);
        CHECK(*actual.value == expected);
    });
    auto first = [] {
        const std::string request = "--preset";
        const char *tokens[]{"app", request.c_str()};
        return clap::parse<Constant>(2, tokens);
    }();
    REQUIRE(first);
    REQUIRE(std::holds_alternative<Constant>(*first));
    auto &value = std::get<Constant>(*first).value;
    REQUIRE(value);
    CHECK(*value == expected);
    value->back() = 'z';
    const char *tokens[]{"app", "--preset"};
    auto second = clap::parse<Constant>(2, tokens);
    REQUIRE(second);
    REQUIRE(std::holds_alternative<Constant>(*second));
    CHECK(std::get<Constant>(*second).value == expected);
}
