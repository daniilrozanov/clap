#include "../support.hpp"

#include <array>

namespace {
enum class Bytes {
    Short[[= clap::enum_name("a")]],
    Long[[= clap::enum_name("a\0b")]]
};
struct EnumValue {
    Bytes value;
    bool operator==(const EnumValue &) const = default;
};
struct Constant {
    [[= clap::long_arg("preset", "x\0y")]] std::optional<std::string> value;
};
struct Empty {};
} // namespace

TEST_CASE("enum aliases compare bytes beyond embedded nul", "[parse][stage10][span]") {
    const std::string long_alias{"a\0b", 3};
    const std::string_view long_tokens[]{long_alias};
    parse_test::span_success(EnumValue{Bytes::Long}, long_tokens);
    const std::string_view short_tokens[]{"a"};
    parse_test::span_success(EnumValue{Bytes::Short}, short_tokens);

    const std::string unknown{"a\0c", 3};
    const std::string_view bad_tokens[]{unknown};
    auto result = clap::parse<EnumValue>(bad_tokens);
    REQUIRE_FALSE(result);
    CHECK(result.error().code == clap::parse_errc::invalid_value);
    CHECK(result.error().argument_index == 0);
    CHECK(parse_test::contains_context(result.error().message, "value"));
}

TEST_CASE("constant text preserves embedded nul in independent optional storage",
          "[parse][stage11][span]") {
    const std::string expected{"x\0y", 3};
    parse_test::inspect<Constant>({"app", "--preset"}, [&](const Constant &actual) {
        REQUIRE(actual.value);
        CHECK(*actual.value == expected);
    });
    auto first = [] {
        const std::string request = "--preset";
        const std::string_view tokens[]{request};
        return clap::parse<Constant>(tokens);
    }();
    REQUIRE(first);
    REQUIRE(std::holds_alternative<Constant>(*first));
    auto &value = std::get<Constant>(*first).value;
    REQUIRE(value);
    CHECK(*value == expected);
    value->back() = 'z';
    const std::string_view tokens[]{"--preset"};
    auto second = clap::parse<Constant>(tokens);
    REQUIRE(second);
    REQUIRE(std::holds_alternative<Constant>(*second));
    CHECK(std::get<Constant>(*second).value == expected);
}

TEST_CASE("version text preserves embedded nul and owns all bytes", "[parse][stage16][span]") {
    constexpr clap::settings options{.version = "v\0x"};
    const std::string expected{"v\0x", 3};
    auto first = [] {
        const std::string request = "--version";
        const std::string_view tokens[]{request};
        return clap::parse<Empty, options>(tokens);
    }();
    REQUIRE(first);
    REQUIRE(std::holds_alternative<clap::version_request>(*first));
    auto &text = std::get<clap::version_request>(*first).text;
    CHECK(text == expected);
    text.back() = 'z';
    parse_test::version<Empty, options>({"app", "--version"}, expected);
}
