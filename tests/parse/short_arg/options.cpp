#include "../support.hpp"
namespace {
struct Args {
    [[ = clap::short_arg('o'), = clap::long_arg("output") ]] std::string _output;
    bool operator==(const Args &) const = default;
};
struct Flag {
    [[= clap::short_arg]] bool flag = false;
    [[= clap::long_arg("f")]] bool other = false;
    bool operator==(const Flag &) const = default;
};
} // namespace
TEST_CASE("short options accept separate and attached values", "[parse][short]") {
    SECTION("separate") { parse_test::success(Args{"a"}, {"app", "-o", "a"}); }
    SECTION("attached") { parse_test::success(Args{"a"}, {"app", "-oa"}); }
    SECTION("empty") { parse_test::success(Args{""}, {"app", "-o", ""}); }
    SECTION("equals is literal") { parse_test::success(Args{"=a"}, {"app", "-o=a"}); }
    SECTION("equals alone is a value") { parse_test::success(Args{"="}, {"app", "-o="}); }
}
TEST_CASE("short and long namespaces are separate", "[parse][short]") {
    parse_test::success(Flag{true, false}, {"app", "-f"});
    parse_test::success(Flag{false, true}, {"app", "--f"});
}
TEST_CASE("short value requires a token", "[parse][short]") {
    parse_test::error<Args>({"app", "-o"}, clap::parse_errc::missing_value, 1, "-o");
}
TEST_CASE("short aliases share assignments with long aliases", "[parse][short]") {
    parse_test::success(Args{"b"}, {"app", "-oa", "--output=b"});
    parse_test::success(Args{"b"}, {"app", "--output=a", "-ob"});
}
TEST_CASE("short names and conversion errors preserve indices", "[parse][short]") {
    struct Number {
        [[= clap::short_arg('n')]] int number = 0;
    };
    SECTION("unknown name") { parse_test::error<Number>({"app", "-z"}, clap::parse_errc::unknown_option, 1, "-z"); }
    SECTION("separate") { parse_test::error<Number>({"app", "-n", "bad"}, clap::parse_errc::invalid_value, 2, "-n"); }
    SECTION("attached") { parse_test::error<Number>({"app", "-nbad"}, clap::parse_errc::invalid_value, 1, "-n"); }
}
TEST_CASE("short Boolean aliases assign explicit opposite values", "[parse][short]") {
    struct Flags {
        [[ = clap::short_arg('q'), = clap::short_arg('Q', false) ]] bool quiet = true;
        bool operator==(const Flags &) const = default;
    };
    parse_test::success(Flags{false}, {"app", "-Q"});
    parse_test::success(Flags{true}, {"app", "-Q", "-q"});
}

TEST_CASE("digit short values consume suffixes and preserve error indices", "[parse][short]") {
    struct args {
        [[= clap::short_arg('1')]] int value = 0;
        [[= clap::short_arg('2')]] bool flag;
        bool operator==(const args &) const = default;
    };
    parse_test::success(args{2, false}, {"app", "-12"});
    parse_test::success(args{2, false}, {"app", "-1", "2"});
    parse_test::error<args>({"app", "-1"}, clap::parse_errc::missing_value, 1, "-1");
    parse_test::error<args>({"app", "-1=2"}, clap::parse_errc::invalid_value, 1, "-1");
    parse_test::error<args>({"app", "-1", "bad"}, clap::parse_errc::invalid_value, 2, "-1");
    parse_test::error<args>({"app", "--1"}, clap::parse_errc::unknown_option, 1, "--1");
}

TEST_CASE("pending negative values take precedence over declared digit flags", "[parse][short]") {
    struct args {
        [[ = clap::short_arg('9'), = clap::long_arg ]] int limit;
        [[= clap::short_arg('1')]] bool one;
        [[= clap::short_arg('0')]] bool zero;
        bool operator==(const args &) const = default;
    };
    parse_test::success(args{-10, false, false}, {"app", "-9", "-10"});
    parse_test::success(args{-10, false, false}, {"app", "-9-10"});
    parse_test::success(args{-10, false, false}, {"app", "--limit", "-10"});
    parse_test::success(args{-10, false, false}, {"app", "--limit=-10"});
    parse_test::success(args{-10, true, true}, {"app", "-9", "-10", "-10"});
}

TEST_CASE("punctuation short aliases consume values literally", "[parse][short]") {
    struct args {
        [[ = clap::short_arg('@'), = clap::short_arg('"'), = clap::short_arg('\\'),
           = clap::long_arg ]] std::string output = "";
        [[= clap::short_arg('#')]] bool flag;
        bool operator==(const args &) const = default;
    };
    parse_test::success(args{"value", false}, {"app", "-@", "value"});
    parse_test::success(args{"value", false}, {"app", "-@value"});
    parse_test::success(args{"value", false}, {"app", "-\"value"});
    parse_test::success(args{"value", false}, {"app", "-\\value"});
    parse_test::success(args{"=value", false}, {"app", "-@=value"});
    parse_test::success(args{"", false}, {"app", "-@", ""});
    parse_test::success(args{"-#", false}, {"app", "-@", "-#"});
    parse_test::success(args{"--", false}, {"app", "-@", "--"});
    parse_test::success(args{"second", true}, {"app", "-@first", "-#", "--output=second"});
    parse_test::error<args>({"app", "-@"}, clap::parse_errc::missing_value, 1, "-@");
    parse_test::error<args>({"app", "--@"}, clap::parse_errc::unknown_option, 1, "--@");
}

TEST_CASE("punctuation short values preserve conversion boundaries and error indices", "[parse][short]") {
    struct args {
        [[ = clap::short_arg('='), = clap::short_arg(':') ]] int value = 0;
        bool operator==(const args &) const = default;
    };
    parse_test::success(args{12}, {"app", "-=12"});
    parse_test::success(args{12}, {"app", "-=", "12"});
    parse_test::success(args{-12}, {"app", "-:-12"});
    parse_test::error<args>({"app", "-==12"}, clap::parse_errc::invalid_value, 1, "-=");
    parse_test::error<args>({"app", "-:bad"}, clap::parse_errc::invalid_value, 1, "-:");
    parse_test::error<args>({"app", "-:", "bad"}, clap::parse_errc::invalid_value, 2, "-:");
    parse_test::error<args>({"app", "-="}, clap::parse_errc::missing_value, 1, "-=");
}

TEST_CASE("explicit underscore short aliases select their field", "[parse][short]") {
    struct args {
        [[= clap::short_arg('_')]] int _value;
        bool operator==(const args &) const = default;
    };
    parse_test::success(args{3}, {"app", "-_3"});
}
