#include <clap/parse.h>

#include "../support.hpp"

namespace {
struct Large {
    // Exceed libstdc++'s small trivially-copyable alternative optimization.
    long double a;
    long double b;
    long double c;
    long double d;
    long double e;
    long double f;
    long double g;
    long double h;
    long double i;
    long double j;
    long double k;
    long double l;
    long double m;
    long double n;
    long double o;
    long double p;
    long double q;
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
    CHECK_NOTHROW((clap::detail::reset_fields<clap::detail::command_schema<Root, clap::settings{}>>(args)));
}

TEST_CASE("valueless command storage does not prevent terminal or error outcomes", "[parse][noexcept][command]") {
    REQUIRE(parse_test::help<Root>({"app", "--help"}));
    REQUIRE(parse_test::help<Root>({"app", "large", "--help"}));
    parse_test::error<Root>({"app", "--unknown"}, clap::parse_errc::unknown_option, 1, "--unknown");
    parse_test::error<Root>({"app", "unknown"}, clap::parse_errc::unknown_command, 1, "unknown");
}
