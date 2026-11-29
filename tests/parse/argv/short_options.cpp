#include "../support.hpp"
namespace {
struct Args {
    [[ = clap::short_arg('o'), = clap::long_arg("output") ]] std::string output;
    bool operator==(const Args &) const = default;
};
struct Flag {
    [[= clap::short_arg]] bool flag = false;
    [[= clap::long_arg("f")]] bool other = false;
    bool operator==(const Flag &) const = default;
};
} // namespace
TEST_CASE("short options accept separate and attached values", "[parse][stage05][short]") {
    SECTION("separate") { parse_test::success(Args{"a"}, {"app", "-o", "a"}); }
    SECTION("attached") { parse_test::success(Args{"a"}, {"app", "-oa"}); }
    SECTION("empty") { parse_test::success(Args{""}, {"app", "-o", ""}); }
    SECTION("equals is literal") { parse_test::success(Args{"=a"}, {"app", "-o=a"}); }
    SECTION("equals alone is a value") { parse_test::success(Args{"="}, {"app", "-o="}); }
}
TEST_CASE("short and long namespaces are separate", "[parse][stage05][short]") {
    parse_test::success(Flag{true, false}, {"app", "-f"});
    parse_test::success(Flag{false, true}, {"app", "--f"});
}
TEST_CASE("short value requires a token", "[parse][stage05][short]") {
    parse_test::error<Args>({"app", "-o"}, clap::parse_errc::missing_value, 1, "o");
}
TEST_CASE("short aliases share assignments with long aliases", "[parse][stage05][short]") {
    parse_test::success(Args{"b"}, {"app", "-oa", "--output=b"});
    parse_test::success(Args{"b"}, {"app", "--output=a", "-ob"});
}
TEST_CASE("short names and conversion errors preserve indices", "[parse][stage05][short]") {
    struct Number {
        [[= clap::short_arg('n')]] int number = 0;
    };
    SECTION("unknown name") {
        parse_test::error<Number>({"app", "-z"}, clap::parse_errc::unknown_option, 1, "z");
    }
    SECTION("separate") {
        parse_test::error<Number>({"app", "-n", "bad"}, clap::parse_errc::invalid_value, 2, "n");
    }
    SECTION("attached") {
        parse_test::error<Number>({"app", "-nbad"}, clap::parse_errc::invalid_value, 1, "n");
    }
}
TEST_CASE("short Boolean aliases assign explicit opposite values", "[parse][stage05][short]") {
    struct Flags {
        [[ = clap::short_arg('q'), = clap::short_arg('Q', false) ]] bool quiet = true;
        bool operator==(const Flags &) const = default;
    };
    parse_test::success(Flags{false}, {"app", "-Q"});
    parse_test::success(Flags{true}, {"app", "-Q", "-q"});
}
