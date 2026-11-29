#include "../support.hpp"
namespace {
struct Args {
    std::string first;
    std::string second;
    [[= clap::long_arg("verbose")]] bool verbose = false;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("separator disables option recognition", "[parse][stage14][separator]") {
    parse_test::success(Args{"--verbose", "--", false}, {"app", "--", "--verbose", "--"});
    parse_test::success(Args{"first", "-x", true}, {"app", "--verbose", "first", "--", "-x"});
}

TEST_CASE("separator preserves allocation conversion and requiredness",
          "[parse][stage14][separator]") {
    struct Values {
        int value;
        std::string text;
        bool operator==(const Values &) const = default;
    };
    SECTION("conversion continues") {
        parse_test::success(Values{-2, "-abc"}, {"app", "--", "-2", "-abc"});
    }
    SECTION("invalid value") {
        parse_test::error<Values>({"app", "--", "bad"}, clap::parse_errc::invalid_value, 2,
                                  "value");
    }
    SECTION("one required field remains") {
        parse_test::error<Values>({"app", "2", "--"}, clap::parse_errc::missing_required_argument,
                                  std::nullopt, "text");
    }
}

TEST_CASE("named value can consume separator without disabling recognition",
          "[parse][stage14][separator]") {
    struct Named {
        [[ = clap::short_arg('o'), = clap::long_arg("output") ]] std::string output;
        [[= clap::short_arg('q')]] bool quiet = false;
        bool operator==(const Named &) const = default;
    };
    parse_test::success(Named{"--", true}, {"app", "--output", "--", "-q"});
    parse_test::success(Named{"--", true}, {"app", "-o", "--", "-q"});
    parse_test::success(Named{"--", true}, {"app", "--output=--", "-q"});
}

TEST_CASE("separator does not switch collection receivers", "[parse][stage14][separator]") {
    struct Collection {
        std::vector<std::string> values;
        [[= clap::short_arg('q')]] bool quiet = false;
        bool operator==(const Collection &) const = default;
    };
    parse_test::success(Collection{{"before", "-qq", "--"}, false},
                        {"app", "before", "--", "-qq", "--"});
}
