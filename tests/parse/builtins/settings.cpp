#include "../diagnostics/support.hpp"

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
    parse_test::error<Empty, clap::settings{.help = false, .help_names = {}}>(
        {"app", "-h"}, clap::parse_errc::unknown_option, 1, "-h");
    struct UserHelp {
        [[ = clap::long_arg("help"), = clap::short_arg('h') ]] bool requested = false;
        bool operator==(const UserHelp &) const = default;
    };
    parse_test::success<UserHelp, disabled>(UserHelp{true}, {"app", "-h"});
    parse_test::success<UserHelp, disabled>(UserHelp{true}, {"app", "--help"});
    struct inferred {
        [[= clap::long_arg]] bool help;
    };
    parse_test::inspect<inferred, disabled>({"app", "--help"}, [](const auto &actual) { CHECK(actual.help); });
}

TEST_CASE("digit help aliases respect short group order", "[parse][builtins]") {
    struct args {
        [[= clap::short_arg('q')]] bool quiet;
        int required;
    };
    constexpr clap::settings digits{.help_names = {clap::short_arg('1')}};
    parse_test::help<Empty, digits>({"app", "-1"});
    const auto text = parse_test::help<args, digits>({"app", "-q10"});
    CHECK(text.contains("-1"));
    parse_test::error<args, digits>({"app", "-01"}, clap::parse_errc::unknown_option, 1, "-01");
}

TEST_CASE("punctuation help aliases respect short group order", "[parse][builtins]") {
    constexpr clap::settings options{.help_names = {clap::short_arg('?')}};
    const auto text = parse_test::help<Empty, options>({"app", "-?@"});
    CHECK(text.contains("-?"));
    parse_test::error<Empty, options>({"app", "-@?"}, clap::parse_errc::unknown_option, 1, "-@?");
}

TEST_CASE("long help names reject attached values before returning", "[parse][builtins]") {
    using namespace diagnostic_test;
    diagnostic<Empty, custom>({"app", "--usage="}, expect(clap::parse_errc::unexpected_value, at(1, "--usage=", 8)),
                              {"unexpected value", "'--usage'", "''"});
    diagnostic<Empty, custom>({"app", "--usage=ignored"},
                              expect(clap::parse_errc::unexpected_value, at(1, "--usage=ignored", 8)),
                              {"unexpected value", "'--usage'", "'ignored'"});
}
