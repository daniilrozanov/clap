#include <catch2/catch_test_macros.hpp>

#include <clap/clap.h>

#include <optional>

#include "test_checks.hpp"

struct OkEmpty {};

struct OkOnlyOptional {
    std::optional<int> i;
};

struct OkOnlyRequired {
    int i;
};

struct OkAfter {
    int i;
    int j{};
};

struct Ok2After {
    int i;
    int j{};
    int k{};
};

struct ErrOptionalFirst {
    int i{};
    int j;
};

struct ErrOptionalInBetween {
    int i;
    int j{};
    int k;
};

TEST_CASE("optional positional validation", "[validation][optional]") {
    CHECK(accepts(^^OkEmpty));
    CHECK(accepts(^^OkOnlyOptional));
    CHECK(accepts(^^OkOnlyRequired));
    CHECK(accepts(^^OkAfter));
    CHECK(accepts(^^Ok2After));
    CHECK_FALSE(accepts(^^ErrOptionalFirst));
    CHECK_FALSE(accepts(^^ErrOptionalInBetween));
}

TEST_CASE("positional boolean requirement", "[argument][optional]") {
    using enum clap::detail::field_kind;
    using enum clap::detail::binding_action;
    using enum clap::detail::receiver_shape;

    struct Args {
        bool required;
        bool initialized = false;
        std::optional<bool> optional;
    };

    CHECK(argument_matches(^^Args::required, positional, none, true, scalar, std::nullopt));
    CHECK(argument_matches(^^Args::initialized, positional, none, false, scalar, std::nullopt));
    CHECK(argument_matches(^^Args::optional, positional, none, false, optional, std::nullopt));
    CHECK(accepts(^^Args));

    struct RequiredBeforeValue {
        bool boolean;
        int value;
    };
    CHECK(accepts(^^RequiredBeforeValue));

    struct OptionalBeforeBoolean {
        int value{};
        bool boolean;
    };
    CHECK_FALSE(accepts(^^OptionalBeforeBoolean));
}
