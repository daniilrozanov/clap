#include "../support.hpp"
#include <array>
#include <vector>

namespace {
struct Args {
    std::string prefix;
    [[= clap::remainder]] std::vector<std::string> rest;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("span separator and raw mode agree with argv", "[parse][stage15][span]") {
    parse_test::equivalent(Args{"prefix", {"--", "--help"}}, {"app", "prefix", "--", "--help"});
    parse_test::equivalent(Args{"prefix", {"--help"}}, {"app", "--", "prefix", "--help"});
}
TEST_CASE("span remainder preserves embedded nul and owns its text", "[parse][stage15][span]") {
    auto result = [] {
        std::string raw{"a\0b", 3};
        std::array<std::string_view, 2> tokens{"prefix", raw};
        return clap::parse<Args>(tokens);
    }();
    REQUIRE(result);
    REQUIRE(std::holds_alternative<Args>(*result));
    CHECK(std::get<Args>(*result).prefix == "prefix");
    CHECK(std::get<Args>(*result).rest == std::vector<std::string>{std::string{"a\0b", 3}});
}
