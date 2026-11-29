#include "../support.hpp"
namespace {
struct Args {
    [[ = clap::long_arg("flag"), = clap::long_arg("disable", false) ]] bool flag;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("long flags assign rather than toggle", "[parse][stage04][long]") {
    SECTION("absence") { parse_test::success(Args{false}, {"app"}); }
    SECTION("positive") { parse_test::success(Args{true}, {"app", "--flag"}); }
    SECTION("positive repeated") { parse_test::success(Args{true}, {"app", "--flag", "--flag"}); }
    SECTION("negative last") { parse_test::success(Args{false}, {"app", "--flag", "--disable"}); }
    SECTION("positive last") { parse_test::success(Args{true}, {"app", "--disable", "--flag"}); }
}
TEST_CASE("long flag rejects attached value", "[parse][stage04][long]") {
    parse_test::error<Args>({"app", "--flag=false"}, clap::parse_errc::unexpected_value, 1, "flag");
}
