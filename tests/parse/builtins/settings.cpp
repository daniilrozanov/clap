#include "../support.hpp"

namespace {
struct Empty {};
constexpr clap::settings disabled{.help = false};
constexpr clap::settings custom{.help_names = {clap::short_arg('H'), clap::long_arg("usage")}};
} // namespace

TEST_CASE("help settings replace rather than extend names", "[parse][builtins]") {
    parse_test::help<Empty>({"app", "-h"});
    parse_test::help<Empty>({"app", "--help"});
    parse_test::help<Empty, custom>({"app", "-H"});
    parse_test::help<Empty, custom>({"app", "--usage"});
    parse_test::error<Empty, custom>({"app", "-h"}, clap::parse_errc::unknown_option, 1, "-h");
    parse_test::error<Empty, custom>({"app", "--help"}, clap::parse_errc::unknown_option, 1, "--help");
}

TEST_CASE("disabled help names may be used by user fields", "[parse][builtins]") {
    parse_test::error<Empty, disabled>({"app", "--help"}, clap::parse_errc::unknown_option, 1, "--help");
    struct UserHelp {
        [[ = clap::long_arg("help"), = clap::short_arg('h') ]] bool requested = false;
        bool operator==(const UserHelp &) const = default;
    };
    parse_test::success<UserHelp, disabled>(UserHelp{true}, {"app", "-h"});
}

TEST_CASE("digit help aliases respect short group order", "[parse][builtins]") {
    struct args {
        [[= clap::short_arg('q')]] bool quiet;
        int required;
    };
    constexpr clap::settings digits{.help_names = {clap::short_arg('1')}};
    const auto text = parse_test::help<args, digits>({"app", "-1"});
    REQUIRE(text);
    CHECK(text->contains("-1"));
    parse_test::help<args, digits>({"app", "-q10"});
    parse_test::error<args, digits>({"app", "-01"}, clap::parse_errc::unknown_option, 1, "-01");
}

TEST_CASE("punctuation help aliases respect short group order", "[parse][builtins]") {
    constexpr clap::settings options{.help_names = {clap::short_arg('?')}};
    const auto text = parse_test::help<Empty, options>({"app", "-?@"});
    REQUIRE(text);
    CHECK(text->contains("-?"));
    parse_test::error<Empty, options>({"app", "-@?"}, clap::parse_errc::unknown_option, 1, "-@?");
}

TEST_CASE("long help names reject attached values before returning", "[parse][builtins]") {
    constexpr const char *values[]{"", "ignored"};
    for (const auto value : values) {
        parse_test::argv_input input{"app", std::string("--usage=") + value};
        const auto result = clap::parse<Empty, custom>(input.argc(), input.argv());
        REQUIRE_FALSE(result);
        const auto &error = result.error();
        parse_test::check_failure(error, input, clap::parse_errc::unexpected_value, 1);
        CHECK(error.location()->fragment() == value);
        CHECK(error.starts_attached_value());
        const auto message = error.to_string();
        CHECK(message.contains("unexpected value"));
        CHECK(message.contains("'--usage'"));
        CHECK(message.contains("'" + std::string(value) + "'"));
    }
}
