#include <catch2/catch_test_macros.hpp>

#include <clap/clap.h>

#include <optional>
#include <vector>

#include "test_checks.hpp"

template <typename T>
using vec = std::vector<T>;

using vec_int = std::vector<int>;

// clang-format off
struct A {
    [[=clap::long_arg]]
    int a;

    [[=clap::short_arg]]
    int b;

    int c;

    std::vector<int> d;

    [[=clap::short_arg]]
    std::vector<int> e;

    vec<int> f;

    vec_int g;

    int h = 5;

    std::optional<int> i;

    [[=clap::short_arg('m')]]
    int j;
};
// clang-format on

TEST_CASE("argument initialization", "[argument]") {
    using enum clap::detail::argument::Kind;
    using enum clap::detail::argument::Action;
    using enum clap::detail::argument::Requirement;
    using enum clap::detail::argument::Appearance;

    CHECK(argument_matches(^^A::a, Named, Value, Required, Single, std::nullopt));
    CHECK(argument_matches(^^A::b, Named, Value, Required, Single, 'b'));
    CHECK(argument_matches(^^A::c, Positional, None, Required, Single, std::nullopt));
    CHECK(argument_matches(^^A::d, Positional, None, Optional, Multiple, std::nullopt));
    CHECK(argument_matches(^^A::e, Named, Value, Optional, Multiple, 'e'));
    CHECK(argument_matches(^^A::f, Positional, None, Optional, Multiple, std::nullopt));
    CHECK(argument_matches(^^A::g, Positional, None, Optional, Multiple, std::nullopt));
    CHECK(argument_matches(^^A::h, Positional, None, Optional, Single, std::nullopt));
    CHECK(argument_matches(^^A::i, Positional, None, Optional, Single, std::nullopt));
    CHECK(argument_matches(^^A::j, Named, Value, Required, Single, 'm'));
}

TEST_CASE("named flag and count initialization", "[argument][annotations]") {
    using enum clap::detail::argument::Kind;
    using enum clap::detail::argument::Action;
    using enum clap::detail::argument::Requirement;
    using enum clap::detail::argument::Appearance;

    // clang-format off
    struct Args {
        [[=clap::long_arg]] bool flag;
        [[=clap::short_arg]] bool shortFlag;
        [[=clap::long_arg, =clap::count]] int verbosity;
        [[=clap::short_arg, =clap::count]] unsigned repetitions;
        [[=clap::long_arg, =clap::count]] long initialized = 3;
        [[=clap::long_arg]] int value = 3;
        [[=clap::long_arg]] std::optional<int> optionalValue;
    };
    // clang-format on

    CHECK(argument_matches(^^Args::flag, Named, Constant, Optional, Single, std::nullopt));
    CHECK(argument_matches(^^Args::shortFlag, Named, Constant, Optional, Single, 's'));
    CHECK(argument_matches(^^Args::verbosity, Named, Increment, Optional, Single, std::nullopt));
    CHECK(argument_matches(^^Args::repetitions, Named, Increment, Optional, Single, 'r'));
    CHECK(argument_matches(^^Args::initialized, Named, Increment, Optional, Single, std::nullopt));
    CHECK(argument_matches(^^Args::value, Named, Value, Optional, Single, std::nullopt));
    CHECK(argument_matches(^^Args::optionalValue, Named, Value, Optional, Single, std::nullopt));
}
