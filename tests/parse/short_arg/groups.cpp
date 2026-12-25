#include "../support.hpp"
namespace {
struct Args {
    [[ = clap::short_arg('q'), = clap::short_arg('Q', false) ]] bool quiet = false;
    [[= clap::short_arg('v')]] bool verbose = false;
    [[= clap::short_arg('o')]] std::string output = "";
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("short groups execute actions in input order", "[parse][short]") {
    SECTION("zero-value names") { parse_test::success(Args{true, true, ""}, {"app", "-qv"}); }
    SECTION("opposite names") { parse_test::success(Args{false, false, ""}, {"app", "-qQ"}); }
    SECTION("attached suffix") { parse_test::success(Args{true, true, "file"}, {"app", "-qvofile"}); }
    SECTION("separate value") { parse_test::success(Args{true, true, "file"}, {"app", "-qvo", "file"}); }
    SECTION("suffix is not rescanned") { parse_test::success(Args{false, false, "-qv"}, {"app", "-o-qv"}); }
}
TEST_CASE("short group reports bad member at original index", "[parse][short]") {
    SECTION("unknown") {
        parse_test::error<Args>({"app", "-qz"}, clap::parse_errc::unknown_option, 1, "'-z' in '-qz'");
    }
    SECTION("equals") {
        parse_test::error<Args>({"app", "-q=false"}, clap::parse_errc::unknown_option, 1, "'-=' in '-q=false'");
    }
}
TEST_CASE("short group value keeps the source token index", "[parse][short]") {
    struct Number {
        [[= clap::short_arg('q')]] bool quiet = false;
        [[= clap::short_arg('n')]] int number = 0;
    };
    SECTION("attached") { parse_test::error<Number>({"app", "-qnbad"}, clap::parse_errc::invalid_value, 1, "-n"); }
    SECTION("separate") { parse_test::error<Number>({"app", "-qn", "bad"}, clap::parse_errc::invalid_value, 2, "-n"); }
    SECTION("missing") { parse_test::error<Number>({"app", "-qn"}, clap::parse_errc::missing_value, 1, "-n"); }
}

TEST_CASE("digit and letter short aliases share grouped action ordering", "[parse][short]") {
    struct args {
        [[ = clap::short_arg('1'), = clap::short_arg('q', false) ]] bool one;
        [[= clap::short_arg('2')]] bool two;
        [[ = clap::short_arg('3'), = clap::short_arg('v'), = clap::count ]] int count;
        bool operator==(const args &) const = default;
    };
    parse_test::success(args{true, false, 0}, {"app", "-1"});
    parse_test::success(args{true, true, 0}, {"app", "-12"});
    parse_test::success(args{false, true, 2}, {"app", "-1v2q3"});
    parse_test::success(args{true, true, 0}, {"app", "-q21"});
    parse_test::error<args>({"app", "-12x"}, clap::parse_errc::unknown_option, 1, "-12x");
}

TEST_CASE("punctuation short groups preserve actions and value boundaries", "[parse][short]") {
    struct args {
        [[ = clap::short_arg('^'), = clap::short_arg('$', false) ]] bool flag;
        [[ = clap::short_arg('#'), = clap::short_arg('1'), = clap::count ]] int count;
        [[= clap::short_arg('=')]] bool equal;
        [[ = clap::short_arg(','), = clap::short_arg('v') ]] std::string output = "";
        bool operator==(const args &) const = default;
    };
    parse_test::success(args{true, 2, true, "a,b"}, {"app", "-^1#=,a,b"});
    parse_test::success(args{false, 1, true, "-^#"}, {"app", "-^$#=v", "-^#"});
    parse_test::success(args{true, 1, true, ""}, {"app", "-^=#"});
    parse_test::success(args{true, 0, false, "^#"}, {"app", "-^,^#"});
    parse_test::error<args>({"app", "-^,"}, clap::parse_errc::missing_value, 1, "-,");
    parse_test::error<args>({"app", "-^?"}, clap::parse_errc::unknown_option, 1, "-^?");
    parse_test::error<args>({"app", "-^-"}, clap::parse_errc::unknown_option, 1, "-^-");
    parse_test::error<args, clap::settings{.on_repeat = clap::repeat_policy::error}>(
        {"app", "-^$"}, clap::parse_errc::repeated_argument, 1, "-$");
}
