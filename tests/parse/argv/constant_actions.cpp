#include "../support.hpp"
namespace {
struct Args {
    [[ = clap::long_arg("value"), = clap::long_arg("default", 4),
       = clap::short_arg('z', 0) ]] int value;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("constant and value aliases execute in order", "[parse][stage11][constant]") {
    parse_test::success(Args{4}, {"app", "--default"});
    parse_test::success(Args{0}, {"app", "-z"});
    parse_test::success(Args{4}, {"app", "--value", "3", "--default"});
    parse_test::success(Args{3}, {"app", "--default", "--value", "3"});
}
TEST_CASE("constant aliases are required zero-value actions", "[parse][stage11][constant]") {
    SECTION("absent") {
        parse_test::error<Args>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt,
                                "value");
    }
    SECTION("attached value") {
        parse_test::error<Args>({"app", "--default=1"}, clap::parse_errc::unexpected_value, 1,
                                "default");
    }
    SECTION("next token") {
        parse_test::error<Args>({"app", "--default", "extra"},
                                clap::parse_errc::unexpected_argument, 2, "extra");
    }
}
