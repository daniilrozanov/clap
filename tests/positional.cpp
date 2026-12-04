#include <catch2/catch_test_macros.hpp>

#include <clap/clap.h>

#include <vector>

#include "test_checks.hpp"

struct OkEmpty {};

// clang-format off
struct OkNoPositional {
    [[=clap::long_arg]] int a;
};
// clang-format on

struct OkNoMultiArg {
    int a;
};

struct OkOnlyMultiArg {
    std::vector<int> a;
};

struct OkLastMultiArg {
    int a;
    int b;
    std::vector<int> c;
};

struct ErrNotLastMultiArg {
    std::vector<int> a;
    int b;
};

struct ErrMoreThan1MultiArg {
    std::vector<int> a;
    std::vector<int> b;
};

TEST_CASE("positional validation", "[validation][positional]") {
    CHECK(valid_positional(^^OkEmpty));
    CHECK(valid_positional(^^OkNoPositional));
    CHECK(valid_positional(^^OkNoMultiArg));
    CHECK(valid_positional(^^OkOnlyMultiArg));
    CHECK(valid_positional(^^OkLastMultiArg));
    CHECK_FALSE(valid_positional(^^ErrNotLastMultiArg));
    CHECK_FALSE(valid_positional(^^ErrMoreThan1MultiArg));
}

TEST_CASE("boolean multiarg validation", "[validation][positional]") {
    using enum clap::detail::argument::Kind;
    using enum clap::detail::argument::Action;
    using enum clap::detail::argument::Requirement;
    using enum clap::detail::argument::Appearance;

    struct PositionalBooleans {
        std::vector<bool> values;
    };
    // clang-format off
    struct NamedBooleans {
        [[=clap::long_arg]] std::vector<bool> values;
    };
    struct NamedValues {
        [[=clap::long_arg]] std::vector<int> values;
    };
    // clang-format on

    CHECK(argument_matches(^^PositionalBooleans::values, Positional, None, Optional, Multiple, std::nullopt));
    CHECK(valid_positional(^^PositionalBooleans));
    CHECK_FALSE(accepts(^^NamedBooleans, [](const auto &) {
      clap::detail::validate_schema(^^NamedBooleans);
    }));
    CHECK(argument_matches(^^NamedValues::values, Named, Value, Optional, Multiple, std::nullopt));
    CHECK(valid_positional(^^NamedValues));
}
