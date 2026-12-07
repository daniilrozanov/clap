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

    [[=clap::short_arg]]
    std::vector<int> e;

    int h = 5;

    std::optional<int> i;

    [[=clap::short_arg('m')]]
    int j;
};

struct D {
    std::vector<int> d;
};

struct F {
    vec<int> f;
};

struct G {
    vec_int g;
};
// clang-format on

TEST_CASE("argument initialization", "[argument]") {
    using enum clap::detail::field_kind;
    using enum clap::detail::binding_action;
    using enum clap::detail::receiver_shape;

    CHECK(argument_matches(^^A::a, named, value, true, scalar, std::nullopt));
    CHECK(argument_matches(^^A::b, named, value, true, scalar, 'b'));
    CHECK(argument_matches(^^A::c, positional, none, true, scalar, std::nullopt));
    CHECK(argument_matches(^^D::d, positional, none, false, collection, std::nullopt));
    CHECK(argument_matches(^^A::e, named, value, false, collection, 'e'));
    CHECK(argument_matches(^^F::f, positional, none, false, collection, std::nullopt));
    CHECK(argument_matches(^^G::g, positional, none, false, collection, std::nullopt));
    CHECK(argument_matches(^^A::h, positional, none, false, scalar, std::nullopt));
    CHECK(argument_matches(^^A::i, positional, none, false, optional, std::nullopt));
    CHECK(argument_matches(^^A::j, named, value, true, scalar, 'm'));
}

TEST_CASE("named flag and count initialization", "[argument][annotations]") {
    using enum clap::detail::field_kind;
    using enum clap::detail::binding_action;
    using enum clap::detail::receiver_shape;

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

    CHECK(argument_matches(^^Args::flag, named, constant, false, scalar, std::nullopt));
    CHECK(argument_matches(^^Args::shortFlag, named, constant, false, scalar, 's'));
    CHECK(argument_matches(^^Args::verbosity, counter, increment, false, scalar, std::nullopt));
    CHECK(argument_matches(^^Args::repetitions, counter, increment, false, scalar, 'r'));
    CHECK(argument_matches(^^Args::initialized, counter, increment, false, scalar, std::nullopt));
    CHECK(argument_matches(^^Args::value, named, value, false, scalar, std::nullopt));
    CHECK(argument_matches(^^Args::optionalValue, named, value, false, optional, std::nullopt));
}
