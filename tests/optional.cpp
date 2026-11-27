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
