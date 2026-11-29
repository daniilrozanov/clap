#include "../support.hpp"
namespace {
struct Args {
    std::string required;
};
} // namespace
TEST_CASE("help terminates before missing checks and later errors", "[parse][stage16][help]") {
    parse_test::argv_input input{"app", "--help", "--unknown"};
    auto result = clap::parse<Args>(input.argc(), input.argv());
    REQUIRE(result);
    REQUIRE(std::holds_alternative<clap::help_request>(*result));
    CHECK_FALSE(std::get<clap::help_request>(*result).text.empty());
}
TEST_CASE("earlier input error is not hidden by help", "[parse][stage16][help]") {
    parse_test::error<Args>({"app", "--unknown", "--help"}, clap::parse_errc::unknown_option, 1,
                            "unknown");
}
