#include "../support.hpp"

namespace {
struct Constant {
    [[= clap::long_arg("preset", "x\0y")]] std::optional<std::string> value;
};
struct Empty {};
} // namespace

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

TEST_CASE("version text preserves embedded nul in static storage", "[parse][version]") {
    constexpr clap::settings options{.version = "v\0x"};
    constexpr std::string_view expected{"v\0x", 3};
    const auto text = [] {
        const std::string request = "--version";
        const char *tokens[]{"app", request.c_str()};
        auto result = clap::parse<Empty, options>(2, tokens);
        REQUIRE(result);
        REQUIRE(std::holds_alternative<clap::version_request>(*result));
        return std::get<clap::version_request>(*result).text;
    }();
    CHECK(text == expected);
    const char *tokens[]{"app", "--version"};
    auto result = clap::parse<Empty, options>(2, tokens);
    REQUIRE(result);
    REQUIRE(std::holds_alternative<clap::version_request>(*result));
    CHECK(std::get<clap::version_request>(*result).text == expected);
    CHECK(std::get<clap::version_request>(*result).text.data() == text.data());
    parse_test::version<Empty, options>({"app", "--version"}, expected);
}

TEST_CASE("long version text outlives settings input and result", "[parse][version]") {
    constexpr std::string_view expected =
        "application 7.3 with a version description longer than small-string storage, "
        "including build metadata and the complete unmodified release description";
    const auto text = [] {
        constexpr clap::settings options{.version = expected};
        const std::string request = "--version";
        const char *tokens[]{"app", request.c_str()};
        auto result = clap::parse<Empty, options>(2, tokens);
        REQUIRE(result);
        REQUIRE(std::holds_alternative<clap::version_request>(*result));
        return std::get<clap::version_request>(*result).text;
    }();
    CHECK(text == expected);
}
