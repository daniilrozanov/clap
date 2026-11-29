#include "../support.hpp"
#include <array>
namespace {
struct Text {
    std::string text;
};
struct Character {
    char value;
};
} // namespace
TEST_CASE("span string preserves and owns embedded nul", "[parse][stage03][span]") {
    std::string input{"a\0b", 3};
    std::array<std::string_view, 1> tokens{input};
    auto result = clap::parse<Text>(tokens);
    REQUIRE(result);
    REQUIRE(std::holds_alternative<Text>(*result));
    input[0] = 'x';
    CHECK(std::get<Text>(*result).text == std::string{"a\0b", 3});
}
TEST_CASE("span char accepts a nul byte", "[parse][stage03][span]") {
    char value = '\0';
    std::array<std::string_view, 1> tokens{std::string_view(&value, 1)};
    auto result = clap::parse<Character>(tokens);
    REQUIRE(result);
    REQUIRE(std::holds_alternative<Character>(*result));
    CHECK(std::get<Character>(*result).value == '\0');
}
