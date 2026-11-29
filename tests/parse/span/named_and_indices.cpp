#include "../support.hpp"
#include <array>
namespace {
struct Args {
    [[ = clap::long_arg("count"), = clap::short_arg('c') ]] int count;
};
} // namespace
TEST_CASE("span named value errors use zero-based original indices", "[parse][stage07][span]") {
    SECTION("separate long") {
        std::array<std::string_view, 2> tokens{"--count", "bad"};
        auto result = clap::parse<Args>(tokens);
        REQUIRE_FALSE(result);
        CHECK(result.error().code == clap::parse_errc::invalid_value);
        CHECK(result.error().argument_index == 1);
        CHECK(result.error().message.find("count") != std::string::npos);
    }
    SECTION("attached short") {
        std::array<std::string_view, 1> tokens{"-cbad"};
        auto result = clap::parse<Args>(tokens);
        REQUIRE_FALSE(result);
        CHECK(result.error().code == clap::parse_errc::invalid_value);
        CHECK(result.error().argument_index == 0);
        CHECK(result.error().message.find("count") != std::string::npos);
    }
}
