#include <clap/parse.h>

#include "../support.hpp"

namespace {
struct Large {
    // Exceed libstdc++'s small trivially-copyable alternative optimization.
    long double a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p, q;
};

struct initialization_failure {};

struct Conversion {
    operator Large() const { throw initialization_failure{}; }
};

int invalidate(std::variant<std::monostate, Large> &command) noexcept {
    try {
        command.emplace<1>(Conversion{});
    } catch (const initialization_failure &) {
    }
    return 0;
}

struct Root {
    [[= clap::subcommand]] std::variant<std::monostate, Large> command;
    [[= clap::long_arg]] int trigger = invalidate(command);
};
} // namespace

TEST_CASE("reset handles valueless command storage left by a nonthrowing initializer", "[parse][noexcept][command]") {
    STATIC_REQUIRE(noexcept(Root{}));
    STATIC_REQUIRE(clap::nothrow_parseable<Root>);
    Root args{};
    REQUIRE(args.command.valueless_by_exception());
    CHECK_NOTHROW((clap::detail::reset_fields<Root, clap::settings{}>(args)));
}

TEST_CASE("valueless command storage does not prevent terminal or error outcomes", "[parse][noexcept][command]") {
    REQUIRE(parse_test::help<Root>({"app", "--help"}));
    REQUIRE(parse_test::help<Root>({"app", "large", "--help"}));
    parse_test::equivalent_error<Root>({"app", "--unknown"}, clap::parse_errc::unknown_option, 1, "unknown");
    parse_test::equivalent_error<Root>({"app", "unknown"}, clap::parse_errc::unknown_command, 1, "unknown");
    for (const auto tokens : {std::initializer_list<std::string_view>{"--help"},
                              std::initializer_list<std::string_view>{"large", "--help"}}) {
        auto result = clap::parse<Root>(std::span(tokens));
        REQUIRE(result);
        CHECK(std::holds_alternative<clap::help_request>(*result));
    }
}
