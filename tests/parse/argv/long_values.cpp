#include "../support.hpp"

namespace {
struct Args {
    [[ = clap::long_arg, = clap::long_arg("out") ]] std::string output;
    bool operator==(const Args &) const = default;
};
} // namespace

TEST_CASE("long value forms preserve supplied text", "[parse][stage04][long]") {
    SECTION("separate") { parse_test::success(Args{"data"}, {"app", "--output", "data"}); }
    SECTION("attached") { parse_test::success(Args{"data"}, {"app", "--output=data"}); }
    SECTION("empty separate") { parse_test::success(Args{""}, {"app", "--output", ""}); }
    SECTION("empty attached") { parse_test::success(Args{""}, {"app", "--output="}); }
    SECTION("first equals") { parse_test::success(Args{"a=b"}, {"app", "--out=a=b"}); }
    SECTION("option-looking value") {
        parse_test::success(Args{"--help"}, {"app", "--output", "--help"});
    }
}

TEST_CASE("long aliases share last wins", "[parse][stage04][long]") {
    parse_test::success(Args{"second"}, {"app", "--output", "first", "--out", "second"});
}

TEST_CASE("long value errors preserve indices", "[parse][stage04][long]") {
    SECTION("missing value") {
        parse_test::error<Args>({"app", "--output"}, clap::parse_errc::missing_value, 1, "output");
    }
    SECTION("required field") {
        parse_test::error<Args>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt,
                                "output");
    }
}
