#include "../support.hpp"
#include <array>

namespace {
struct Args {
    std::string required;
};
constexpr clap::settings options{.version = "span version"};
} // namespace
TEST_CASE("span help has the same content and independent input lifetime",
          "[parse][stage16][span]") {
    auto argv_text = parse_test::help<Args>({"app", "--help"});
    auto result = [] {
        std::string request = "--help";
        std::array<std::string_view, 1> tokens{request};
        return clap::parse<Args>(tokens);
    }();
    REQUIRE(argv_text);
    REQUIRE(result);
    REQUIRE(std::holds_alternative<clap::help_request>(*result));
    CHECK(std::get<clap::help_request>(*result).text == *argv_text);
}
TEST_CASE("span version owns application text", "[parse][stage16][span]") {
    parse_test::version<Args, options>({"app", "--version"}, "span version");
    auto result = [] {
        std::string request = "--version";
        std::array<std::string_view, 1> tokens{request};
        return clap::parse<Args, options>(tokens);
    }();
    REQUIRE(result);
    REQUIRE(std::holds_alternative<clap::version_request>(*result));
    CHECK(std::get<clap::version_request>(*result).text == "span version");
}
TEST_CASE("span terminal requests do not hide earlier errors", "[parse][stage16][span]") {
    parse_test::equivalent_error<Args>({"app", "--unknown", "--help"},
                                       clap::parse_errc::unknown_option, 1, "unknown");
}
