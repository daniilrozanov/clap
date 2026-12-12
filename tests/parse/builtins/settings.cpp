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

TEST_CASE("help settings replace rather than extend names", "[parse][builtins]") {
    parse_test::help<Empty>({"app", "-h"});
    parse_test::help<Empty>({"app", "--help"});
    parse_test::help<Empty, custom>({"app", "-H"});
    parse_test::help<Empty, custom>({"app", "--usage"});
    parse_test::error<Empty, custom>({"app", "-h"}, clap::parse_errc::unknown_option, 1, "h");
    parse_test::error<Empty, custom>({"app", "--help"}, clap::parse_errc::unknown_option, 1, "help");
}

TEST_CASE("disabled help names may be used by user fields", "[parse][builtins]") {
    parse_test::error<Empty, disabled>({"app", "--help"}, clap::parse_errc::unknown_option, 1, "help");
    struct UserHelp {
        [[ = clap::long_arg("help"), = clap::short_arg('h') ]] bool requested = false;
        bool operator==(const UserHelp &) const = default;
    };
    parse_test::success<UserHelp, disabled>(UserHelp{true}, {"app", "-h"});
}

TEST_CASE("version enablement distinguishes missing and empty text", "[parse][builtins]") {
    parse_test::error<Empty>({"app", "--version"}, clap::parse_errc::unknown_option, 1, "version");
    parse_test::version<Empty, versioned>({"app", "--version"}, "application 7.3");
    parse_test::version<Empty, empty_version>({"app", "--version"}, "");
}

TEST_CASE("custom version aliases replace default names", "[parse][builtins]") {
    parse_test::version<Empty, custom>({"app", "-V"}, "application 7.3");
    parse_test::version<Empty, custom>({"app", "--release"}, "application 7.3");
    parse_test::error<Empty, custom>({"app", "--version"}, clap::parse_errc::unknown_option, 1, "version");
}

TEST_CASE("digit built-in aliases return the first terminal request in a group", "[parse][builtins]") {
    struct args {
        [[= clap::short_arg('q')]] bool quiet;
        int required;
    };
    constexpr clap::settings digits{
        .help_names = {clap::short_arg('1')}, .version = "application 7.3", .version_names = {clap::short_arg('2')}};
    const auto text = parse_test::help<args, digits>({"app", "-1"});
    REQUIRE(text);
    CHECK(text->contains("-1"));
    CHECK(text->contains("-2"));
    parse_test::version<args, digits>({"app", "-2"}, "application 7.3");
    parse_test::help<args, digits>({"app", "-q12"});
    parse_test::version<args, digits>({"app", "-21"}, "application 7.3");
    parse_test::error<args, digits>({"app", "-01"}, clap::parse_errc::unknown_option, 1, "-01");
}

TEST_CASE("punctuation built-in aliases return terminal requests", "[parse][builtins]") {
    constexpr clap::settings options{
        .help_names = {clap::short_arg('?')}, .version = "application 7.3", .version_names = {clap::short_arg('%')}};
    const auto text = parse_test::help<Empty, options>({"app", "-?%"});
    REQUIRE(text);
    CHECK(text->contains("-?"));
    CHECK(text->contains("-%"));
    parse_test::version<Empty, options>({"app", "-%?"}, "application 7.3");
    parse_test::error<Empty, options>({"app", "-@?"}, clap::parse_errc::unknown_option, 1, "-@?");
}

TEST_CASE("first terminal request determines the outcome", "[parse][builtins]") {
    struct Required {
        std::string input;
    };
    parse_test::help<Required, versioned>({"app", "--help", "--version"});
    parse_test::version<Required, versioned>({"app", "--version", "--help", "--unknown"}, "application 7.3");
    parse_test::error<Required, versioned>({"app", "--unknown", "--version"}, clap::parse_errc::unknown_option, 1,
                                           "unknown");
}

TEST_CASE("version initialization precedes requests", "[parse][builtins]") {
    static int calls = 0;
    calls = 0;
    struct InitializedVersion {
        [[= clap::long_arg]] int value = ++calls;
    };
    parse_test::version<InitializedVersion, versioned>({"app", "--version"}, "application 7.3");
    CHECK(calls == 1);
}

TEST_CASE("version text has static immutable storage", "[parse][builtins]") {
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

TEST_CASE("terminal long names reject attached values before returning", "[parse][builtins]") {
    for (auto token : {"--usage=", "--usage=ignored", "--release=", "--release=ignored"}) {
        parse_test::error<Empty, custom>({"app", token}, clap::parse_errc::unexpected_value, 1, token);
    }
}

TEST_CASE("version text preserves embedded nul in static storage", "[parse][version]") {
    constexpr clap::settings options{.version = "v\0x"};
    constexpr std::string_view expected{"v\0x", 3};
    const auto text = [] {
        const std::string request = "--version";
        const char *tokens[]{"app", request.c_str()};
        auto result = clap::parse<Empty, options>(2, tokens);
        REQUIRE(result);
        REQUIRE(std::holds_alternative<clap::version_request>(*result));
        return std::get<clap::version_request>(*result).text;
    }();
    CHECK(text == expected);
    const char *tokens[]{"app", "--version"};
    auto result = clap::parse<Empty, options>(2, tokens);
    REQUIRE(result);
    REQUIRE(std::holds_alternative<clap::version_request>(*result));
    CHECK(std::get<clap::version_request>(*result).text == expected);
    CHECK(std::get<clap::version_request>(*result).text.data() == text.data());
    parse_test::version<Empty, options>({"app", "--version"}, expected);
}

TEST_CASE("long version text outlives settings input and result", "[parse][version]") {
    constexpr std::string_view expected =
        "application 7.3 with a version description longer than small-string storage, "
        "including build metadata and the complete unmodified release description";
    const auto text = [] {
        constexpr clap::settings options{.version = expected};
        const std::string request = "--version";
        const char *tokens[]{"app", request.c_str()};
        auto result = clap::parse<Empty, options>(2, tokens);
        REQUIRE(result);
        REQUIRE(std::holds_alternative<clap::version_request>(*result));
        return std::get<clap::version_request>(*result).text;
    }();
    CHECK(text == expected);
}
