#include <catch2/catch_test_macros.hpp>

#include <clap/clap.h>

#include <optional>
#include <vector>

#include "test_checks.hpp"

template <typename T>
using vec = std::vector<T>;

TEST_CASE("argument annotation inference", "[argument][annotations]") {
    using enum clap::detail::argument::Kind;
    using enum clap::detail::argument::NamedSemantic;
    using enum clap::detail::argument::Requirement;
    using enum clap::detail::argument::Appearance;
    using vec_int = std::vector<int>;

    // clang-format off
    struct A {
        [[=clap::long_arg]] int a;
        [[=clap::short_arg]] int b;
        int c;
        std::vector<int> d;
        [[= clap::short_arg]] std::vector<int> e;
        vec<int> f;
        vec_int g;
        int h = 5;
        std::optional<int> i;
    };
    // clang-format on

    CHECK(argument_matches(^^A::a, Named, Value, Required, Single, std::nullopt));
    CHECK(argument_matches(^^A::b, Named, Value, Required, Single, 'b'));
    CHECK(argument_matches(^^A::c, Positional, None, Required, Single, std::nullopt));
    CHECK(argument_matches(^^A::d, Positional, None, Optional, Multiple, std::nullopt));
    CHECK(argument_matches(^^A::e, Named, Value, Optional, Multiple, 'e'));
    CHECK(argument_matches(^^A::f, Positional, None, Optional, Multiple, std::nullopt));
    CHECK(argument_matches(^^A::g, Positional, None, Optional, Multiple, std::nullopt));
    CHECK(argument_matches(^^A::h, Positional, None, Optional, Single, std::nullopt));
    CHECK(argument_matches(^^A::i, Positional, None, Optional, Single, std::nullopt));
}

TEST_CASE("positional multiarg validation", "[validation][positional]") {
    struct OkEmpty {};
    CHECK(valid_positional(^^OkEmpty));

    struct OkNoPositional {
        [[=clap::long_arg]] int a;
    };
    CHECK(valid_positional(^^OkNoPositional));

    struct OkNoMultiArg {
        int a;
    };
    CHECK(valid_positional(^^OkNoMultiArg));

    struct OkOnlyMultiArg {
        std::vector<int> a;
    };
    CHECK(valid_positional(^^OkOnlyMultiArg));

    struct OkLastMultiArg {
        int a;
        int b;
        std::vector<int> c;
    };
    CHECK(valid_positional(^^OkLastMultiArg));

    struct ErrNotLastMultiArg {
        std::vector<int> a;
        int b;
    };
    CHECK_FALSE(valid_positional(^^ErrNotLastMultiArg));

    struct ErrMoreThan1MultiArg {
        std::vector<int> a;
        std::vector<int> b;
    };
    CHECK_FALSE(valid_positional(^^ErrMoreThan1MultiArg));
}

TEST_CASE("optional positional validation", "[validation][optional]") {
    struct OkEmpty {};
    CHECK(valid_optional(^^OkEmpty));

    struct OkOnlyOptional {
        std::optional<int> i;
    };
    CHECK(valid_optional(^^OkOnlyOptional));

    struct OkOnlyRequired {
        int i;
    };
    CHECK(valid_optional(^^OkOnlyRequired));

    struct OkAfter {
        int i;
        int j{};
    };
    CHECK(valid_optional(^^OkAfter));

    struct Ok2After {
        int i;
        int j{};
        int k{};
    };
    CHECK(valid_optional(^^Ok2After));

    struct ErrOptionalFirst {
        int i{};
        int j;
    };
    CHECK_FALSE(valid_optional(^^ErrOptionalFirst));

    struct ErrOptionalInBetween {
        int i;
        int j{};
        int k;
    };
    CHECK_FALSE(valid_optional(^^ErrOptionalInBetween));
}
