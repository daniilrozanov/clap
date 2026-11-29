#include "../support.hpp"

namespace {
struct Args {
    [[ = clap::long_arg("count"), = clap::short_arg('c') ]] int count;
    [[= clap::short_arg('q')]] bool quiet = false;
    bool operator==(const Args &) const = default;
};
} // namespace

TEST_CASE("span named values agree with argv for each spelling", "[parse][stage07][span]") {
    const std::initializer_list<std::string_view> rows[] = {
        {"app", "--count", "3"}, {"app", "--count=3"}, {"app", "-c", "3"}, {"app", "-c3"}};
    for (auto row : rows)
        parse_test::equivalent(Args{3, false}, row);
}

TEST_CASE("span named value errors use zero-based original indices", "[parse][stage07][span]") {
    SECTION("separate long") {
        parse_test::equivalent_error<Args>({"app", "--count", "bad"},
                                           clap::parse_errc::invalid_value, 2, "count");
    }
    SECTION("attached long") {
        parse_test::equivalent_error<Args>({"app", "--count=bad"}, clap::parse_errc::invalid_value,
                                           1, "count");
    }
    SECTION("separate short") {
        parse_test::equivalent_error<Args>({"app", "-c", "bad"}, clap::parse_errc::invalid_value, 2,
                                           "c");
    }
    SECTION("attached short") {
        parse_test::equivalent_error<Args>({"app", "-cbad"}, clap::parse_errc::invalid_value, 1,
                                           "c");
    }
    SECTION("short group") {
        parse_test::equivalent_error<Args>({"app", "--count", "1", "-qz"},
                                           clap::parse_errc::unknown_option, 3, "z");
    }
    SECTION("missing value") {
        parse_test::equivalent_error<Args>({"app", "--count"}, clap::parse_errc::missing_value, 1,
                                           "count");
    }
}
