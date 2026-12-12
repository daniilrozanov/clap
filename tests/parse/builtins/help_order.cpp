#include "../support.hpp"
namespace {
struct Args {
    std::string required;
};
} // namespace
TEST_CASE("help terminates before missing checks and later errors", "[parse][help]") {
    parse_test::argv_input input{"app", "--help", "--unknown"};
    auto result = clap::parse<Args>(input.argc(), input.argv());
    REQUIRE(result);
    REQUIRE(std::holds_alternative<clap::help_request>(*result));
    CHECK_FALSE(std::get<clap::help_request>(*result).text.empty());
}
TEST_CASE("earlier input error is not hidden by help", "[parse][help]") {
    parse_test::error<Args>({"app", "--unknown", "--help"}, clap::parse_errc::unknown_option, 1, "unknown");
}

TEST_CASE("help is recognized in short groups in input order", "[parse][help]") {
    struct Flags {
        [[= clap::short_arg('q')]] bool quiet = false;
    };
    parse_test::help<Flags>({"app", "-qh", "--unknown"});
    parse_test::error<Flags>({"app", "-zh"}, clap::parse_errc::unknown_option, 1, "z");
    parse_test::help<Flags>({"app", "-hq"});
}

TEST_CASE("help cannot rescue earlier conversion errors", "[parse][help]") {
    struct Number {
        [[= clap::long_arg]] int value = 0;
    };
    parse_test::error<Number>({"app", "--value", "bad", "--help"}, clap::parse_errc::invalid_value, 2, "value");
    parse_test::help<Number>({"app", "--help", "--value", "bad"});
}

TEST_CASE("help runs initializers once before returning", "[parse][help]") {
    static int calls = 0;
    calls = 0;
    struct InitializedHelp {
        [[= clap::long_arg]] int value = ++calls;
    };
    parse_test::help<InitializedHelp>({"app", "--help"});
    CHECK(calls == 1);
}

TEST_CASE("terminal requests and option errors precede unmet vector minima", "[parse][help][min_items]") {
    struct Copy {
        [[= clap::min_items(2)]] std::vector<int> values;
        [[= clap::long_arg]] int number = 0;
        int destination;
    };
    parse_test::help<Copy>({"app", "--help"});
    parse_test::help<Copy>({"app", "1", "--help"});
    parse_test::help<Copy>({"app", "1,2", "bad", "--help"});
    parse_test::version<Copy, clap::settings{.version = "v1"}>({"app", "1", "--version"}, "v1");
    parse_test::error<Copy>({"app", "1", "--unknown"}, clap::parse_errc::unknown_option, 2, "unknown");
    parse_test::error<Copy>({"app", "1,2", "bad", "--number", "invalid"}, clap::parse_errc::invalid_value, 4, "number");
    parse_test::error<Copy>({"app", "bad", "--help"}, clap::parse_errc::invalid_value, 1, "values");
    parse_test::error<Copy, clap::settings{.version = "v1"}>({"app", "bad", "--version"},
                                                             clap::parse_errc::invalid_value, 1, "values");
}
