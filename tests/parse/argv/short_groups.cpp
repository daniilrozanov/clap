#include "../support.hpp"
namespace {
struct Args {
    [[ = clap::short_arg('q'), = clap::short_arg('Q', false) ]] bool quiet = false;
    [[= clap::short_arg('v')]] bool verbose = false;
    [[= clap::short_arg('o')]] std::string output = "";
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("short groups execute actions in input order", "[parse][stage06][short]") {
    SECTION("zero-value names") { parse_test::success(Args{true, true, ""}, {"app", "-qv"}); }
    SECTION("opposite names") { parse_test::success(Args{false, false, ""}, {"app", "-qQ"}); }
    SECTION("attached suffix") {
        parse_test::success(Args{true, true, "file"}, {"app", "-qvofile"});
    }
    SECTION("separate value") {
        parse_test::success(Args{true, true, "file"}, {"app", "-qvo", "file"});
    }
    SECTION("suffix is not rescanned") {
        parse_test::success(Args{false, false, "-qv"}, {"app", "-o-qv"});
    }
}
TEST_CASE("short group reports bad member at original index", "[parse][stage06][short]") {
    SECTION("unknown") {
        parse_test::error<Args>({"app", "-qz"}, clap::parse_errc::unknown_option, 1, "z");
    }
    SECTION("equals") {
        parse_test::error<Args>({"app", "-q=false"}, clap::parse_errc::unknown_option, 1, "=");
    }
}
TEST_CASE("short group value keeps the source token index", "[parse][stage06][short]") {
    struct Number {
        [[= clap::short_arg('q')]] bool quiet = false;
        [[= clap::short_arg('n')]] int number = 0;
    };
    SECTION("attached") {
        parse_test::error<Number>({"app", "-qnbad"}, clap::parse_errc::invalid_value, 1, "n");
    }
    SECTION("separate") {
        parse_test::error<Number>({"app", "-qn", "bad"}, clap::parse_errc::invalid_value, 2, "n");
    }
    SECTION("missing") {
        parse_test::error<Number>({"app", "-qn"}, clap::parse_errc::missing_value, 1, "n");
    }
}
