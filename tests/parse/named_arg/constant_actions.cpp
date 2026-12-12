#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <optional>
#include <type_traits>
namespace {
struct Args {
    static constexpr int ignored = 0;
    [[ = 17, = clap::long_arg("value"), = clap::long_arg("default", 4), = 23, = clap::short_arg('z', 0) ]] int value;
    bool operator==(const Args &) const = default;
};
struct Constant {
    [[= clap::long_arg("preset", "x\0y")]] std::optional<std::string> value;
};
} // namespace
TEST_CASE("constant and value aliases execute in order", "[parse][constant]") {
    STATIC_REQUIRE(noexcept(clap::parse<Args>(0, nullptr)));
    parse_test::success(Args{4}, {"app", "--default"});
    parse_test::success(Args{0}, {"app", "-z"});
    parse_test::success(Args{4}, {"app", "--value", "3", "--default"});
    parse_test::success(Args{3}, {"app", "--default", "--value", "3"});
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

TEST_CASE("constant string views preserve static text and embedded nul", "[parse][constant][string_view]") {
    struct args {
        [[ = clap::long_arg, = clap::long_arg("preset", "x\0y") ]] std::string_view value;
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

TEST_CASE("constant text preserves embedded nul in independent optional storage", "[parse][constant]") {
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
