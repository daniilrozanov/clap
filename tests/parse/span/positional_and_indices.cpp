#include "../support.hpp"

namespace {
struct Args {
    int value;
    bool operator==(const Args &) const = default;
};
struct Text {
    std::string value;
    bool operator==(const Text &) const = default;
};
} // namespace

TEST_CASE("span starts parsing at the first supplied token", "[parse][stage03][span]") {
    parse_test::equivalent(Args{42}, {"argv-only-executable", "42"});
    parse_test::equivalent(Text{"app"}, {"argv-only-executable", "app"});
}

TEST_CASE("span positional errors adjust indices but retain context", "[parse][stage03][span]") {
    parse_test::equivalent_error<Args>({"app", "bad"}, clap::parse_errc::invalid_value, 1, "value");
    parse_test::equivalent_error<Args>({"app"}, clap::parse_errc::missing_required_argument,
                                       std::nullopt, "value");
    parse_test::equivalent_error<Args>({"app", "1", "extra"}, clap::parse_errc::unexpected_argument,
                                       2, "extra");
}
