#include "../support.hpp"

#include <type_traits>

static_assert(std::is_same_v<decltype(clap::version_request::text), std::string_view>);

namespace {
struct Empty {};
constexpr clap::settings disabled{.help = false};
constexpr clap::settings custom{.help_names = {clap::short_arg('H'), clap::long_arg("usage")},
                                .version = "application 7.3",
                                .version_names = {clap::short_arg('V'), clap::long_arg("release")}};
constexpr clap::settings versioned{.version = "application 7.3"};
constexpr clap::settings empty_version{.version = ""};
} // namespace

TEST_CASE("help settings replace rather than extend names", "[parse][stage16][builtins]") {
    parse_test::help<Empty>({"app", "-h"});
    parse_test::help<Empty>({"app", "--help"});
    parse_test::help<Empty, custom>({"app", "-H"});
    parse_test::help<Empty, custom>({"app", "--usage"});
    parse_test::error<Empty, custom>({"app", "-h"}, clap::parse_errc::unknown_option, 1, "h");
    parse_test::error<Empty, custom>({"app", "--help"}, clap::parse_errc::unknown_option, 1, "help");
}

TEST_CASE("disabled help names may be used by user fields", "[parse][stage16][builtins]") {
    parse_test::error<Empty, disabled>({"app", "--help"}, clap::parse_errc::unknown_option, 1, "help");
    struct UserHelp {
        [[ = clap::long_arg("help"), = clap::short_arg('h') ]] bool requested = false;
        bool operator==(const UserHelp &) const = default;
    };
    parse_test::success<UserHelp, disabled>(UserHelp{true}, {"app", "-h"});
}

TEST_CASE("version enablement distinguishes missing and empty text", "[parse][stage16][builtins]") {
    parse_test::error<Empty>({"app", "--version"}, clap::parse_errc::unknown_option, 1, "version");
    parse_test::version<Empty, versioned>({"app", "--version"}, "application 7.3");
    parse_test::version<Empty, empty_version>({"app", "--version"}, "");
}

TEST_CASE("custom version aliases replace default names", "[parse][stage16][builtins]") {
    parse_test::version<Empty, custom>({"app", "-V"}, "application 7.3");
    parse_test::version<Empty, custom>({"app", "--release"}, "application 7.3");
    parse_test::error<Empty, custom>({"app", "--version"}, clap::parse_errc::unknown_option, 1, "version");
}

TEST_CASE("first terminal request determines the outcome", "[parse][stage16][builtins]") {
    struct Required {
        std::string input;
    };
    parse_test::help<Required, versioned>({"app", "--help", "--version"});
    parse_test::version<Required, versioned>({"app", "--version", "--help", "--unknown"}, "application 7.3");
    parse_test::error<Required, versioned>({"app", "--unknown", "--version"}, clap::parse_errc::unknown_option, 1,
                                           "unknown");
}

TEST_CASE("version initialization precedes requests", "[parse][stage16][builtins]") {
    static int calls = 0;
    calls = 0;
    struct InitializedVersion {
        [[= clap::long_arg]] int value = ++calls;
    };
    parse_test::version<InitializedVersion, versioned>({"app", "--version"}, "application 7.3");
    CHECK(calls == 1);
}

TEST_CASE("version text has static immutable storage", "[parse][stage16][builtins]") {
    const auto text = [] {
        parse_test::argv_input input{"app", "--version"};
        auto result = clap::parse<Empty, versioned>(input.argc(), input.argv());
        REQUIRE(result);
        REQUIRE(std::holds_alternative<clap::version_request>(*result));
        return std::get<clap::version_request>(*result).text;
    }();
    CHECK(text == "application 7.3");
    parse_test::argv_input input{"app", "--version"};
    auto result = clap::parse<Empty, versioned>(input.argc(), input.argv());
    REQUIRE(result);
    REQUIRE(std::holds_alternative<clap::version_request>(*result));
    CHECK(std::get<clap::version_request>(*result).text == "application 7.3");
    CHECK(std::get<clap::version_request>(*result).text.data() == text.data());
}

TEST_CASE("terminal long names reject attached values before returning", "[parse][stage16][builtins]") {
    for (auto token : {"--usage=", "--usage=ignored", "--release=", "--release=ignored"}) {
        parse_test::error<Empty, custom>({"app", token}, clap::parse_errc::unexpected_value, 1, token);
        const std::string_view tokens[]{token};
        auto result = clap::parse<Empty, custom>(tokens);
        REQUIRE_FALSE(result);
        CHECK(result.error().code == clap::parse_errc::unexpected_value);
        CHECK(result.error().argument_index == 0);
        CHECK(parse_test::contains_context(result.error().to_string(), token));
    }
}
