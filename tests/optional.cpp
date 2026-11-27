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
    CHECK(valid_optional(^^OkEmpty));
    CHECK(valid_optional(^^OkOnlyOptional));
    CHECK(valid_optional(^^OkOnlyRequired));
    CHECK(valid_optional(^^OkAfter));
    CHECK(valid_optional(^^Ok2After));
    CHECK_FALSE(valid_optional(^^ErrOptionalFirst));
    CHECK_FALSE(valid_optional(^^ErrOptionalInBetween));
}

TEST_CASE("positional boolean requirement", "[argument][optional]") {
    using enum clap::detail::argument::Kind;
    using enum clap::detail::argument::NamedSemantic;
    using enum clap::detail::argument::Requirement;
    using enum clap::detail::argument::Appearance;

    struct Args {
        bool required;
        bool initialized = false;
        std::optional<bool> optional;
    };

    CHECK(argument_matches(^^Args::required, Positional, None, Required, Single, std::nullopt));
    CHECK(argument_matches(^^Args::initialized, Positional, None, Optional, Single, std::nullopt));
    CHECK(argument_matches(^^Args::optional, Positional, None, Optional, Single, std::nullopt));
    CHECK(valid_optional(^^Args));

    struct RequiredBeforeValue {
        bool boolean;
        int value;
    };
    CHECK(valid_optional(^^RequiredBeforeValue));

    struct OptionalBeforeBoolean {
        int value{};
        bool boolean;
    };
    CHECK_FALSE(valid_optional(^^OptionalBeforeBoolean));
}
