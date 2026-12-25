#include "../support.hpp"
namespace {
struct Args {
    std::string first;
    std::string second;
    [[= clap::long_arg("verbose")]] bool verbose = false;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("separator disables option recognition", "[parse][separator]") {
    parse_test::success(Args{"--verbose", "--", false}, {"app", "--", "--verbose", "--"});
    parse_test::success(Args{"first", "-x", true}, {"app", "--verbose", "first", "--", "-x"});
}

TEST_CASE("separator preserves allocation conversion and requiredness", "[parse][separator]") {
    struct Values {
        int value;
        std::string text;
        bool operator==(const Values &) const = default;
    };
    SECTION("conversion continues") { parse_test::success(Values{-2, "-abc"}, {"app", "--", "-2", "-abc"}); }
    SECTION("invalid value") {
        parse_test::error<Values>({"app", "--", "bad"}, clap::parse_errc::invalid_value, 2, "value");
    }
    SECTION("one required field remains") {
        parse_test::error<Values>({"app", "2", "--"}, clap::parse_errc::missing_required_argument, std::nullopt,
                                  "text");
    }
}

TEST_CASE("named value can consume separator without disabling recognition", "[parse][separator]") {
    struct Named {
        [[ = clap::short_arg('o'), = clap::long_arg("output") ]] std::string output;
        [[= clap::short_arg('q')]] bool quiet = false;
        bool operator==(const Named &) const = default;
    };
    parse_test::success(Named{"--", true}, {"app", "--output", "--", "-q"});
    parse_test::success(Named{"--", true}, {"app", "-o", "--", "-q"});
    parse_test::success(Named{"--", true}, {"app", "--output=--", "-q"});
}

TEST_CASE("separator does not switch collection receivers", "[parse][separator]") {
    struct Collection {
        std::vector<std::string> values;
        [[= clap::short_arg('q')]] bool quiet = false;
        bool operator==(const Collection &) const = default;
    };
    parse_test::success(Collection{{"before", "-qq", "--"}, false}, {"app", "before", "--", "-qq", "--"});
}

TEST_CASE("only a recognized separator can stop vector splitting", "[parse][separator][delimiter]") {
    struct Values {
        [[ = clap::short_arg('i'), = clap::long_arg ]] std::vector<std::string> include;
        std::vector<std::string> files;
        bool operator==(const Values &) const = default;
    };
    constexpr clap::settings options{.split_after_separator = false};
    parse_test::success<Values, options>(Values{{"--", "x", "y"}, {"a", "b", "-c,d", "--", "e,f"}},
                                         {"app", "--include", "--", "-i", "x,y", "a,b", "--", "-c,d", "--", "e,f"});
    parse_test::success<Values, options>(Values{{"--"}, {"a", "b"}}, {"app", "-i", "--", "a,b"});
}

TEST_CASE("unsplit operands still go through the element scanner", "[parse][separator][delimiter]") {
    struct Numbers {
        std::vector<int> values;
    };
    parse_test::argv_input input{"app", "1,2", "--", "-3,-2"};
    const auto result =
        clap::parse<Numbers, clap::settings{.split_after_separator = false}>(input.argc(), input.argv());
    REQUIRE_FALSE(result);
    const auto &error = result.error();
    CHECK(error.code() == clap::parse_errc::invalid_value);
    REQUIRE(error.location());
    CHECK(error.location()->argument_index == 3);
    CHECK(error.location()->fragment() == "-3,-2");
    CHECK(error.to_string().contains("'VALUES'"));
    CHECK(error.cause().has_value());
}
