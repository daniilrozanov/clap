#include "../support.hpp"
namespace {
struct Args {
    [[ = clap::short_arg('o'), = clap::long_arg("output") ]] std::string output;
    bool operator==(const Args &) const = default;
};
struct Flag {
    [[ = clap::short_arg, = clap::long_arg("f") ]] bool flag = false;
    bool operator==(const Flag &) const = default;
};
} // namespace
TEST_CASE("short options accept separate and attached values", "[parse][stage05][short]") {
    SECTION("separate") { parse_test::success(Args{"a"}, {"app", "-o", "a"}); }
    SECTION("attached") { parse_test::success(Args{"a"}, {"app", "-oa"}); }
    SECTION("empty") { parse_test::success(Args{""}, {"app", "-o", ""}); }
    SECTION("equals is literal") { parse_test::success(Args{"=a"}, {"app", "-o=a"}); }
}
TEST_CASE("short and long namespaces are separate", "[parse][stage05][short]") {
    parse_test::success(Flag{true}, {"app", "-f"});
    parse_test::success(Flag{true}, {"app", "--f"});
}
TEST_CASE("short value requires a token", "[parse][stage05][short]") {
    parse_test::error<Args>({"app", "-o"}, clap::parse_errc::missing_value, 1, "o");
}
