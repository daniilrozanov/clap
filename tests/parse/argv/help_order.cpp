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

TEST_CASE("help is recognized in short groups in input order", "[parse][stage16][help]") {
    struct Flags {
        [[= clap::short_arg('q')]] bool quiet = false;
    };
    parse_test::help<Flags>({"app", "-qh", "--unknown"});
    parse_test::error<Flags>({"app", "-zh"}, clap::parse_errc::unknown_option, 1, "z");
    parse_test::help<Flags>({"app", "-hq"});
}

TEST_CASE("help cannot rescue earlier conversion errors", "[parse][stage16][help]") {
    struct Number {
        [[= clap::long_arg]] int value = 0;
    };
    parse_test::error<Number>({"app", "--value", "bad", "--help"}, clap::parse_errc::invalid_value,
                              2, "value");
    parse_test::help<Number>({"app", "--help", "--value", "bad"});
}

TEST_CASE("help runs initializers once before returning", "[parse][stage16][help]") {
    static int calls = 0;
    calls = 0;
    struct InitializedHelp {
        [[= clap::long_arg]] int value = ++calls;
    };
    parse_test::help<InitializedHelp>({"app", "--help"});
    CHECK(calls == 1);
}
