#include <catch2/catch_test_macros.hpp>

#include <clap/clap.h>

#include "test_checks.hpp"

// clang-format off
struct OkImplicit {
    [[=clap::long_arg]]
    bool help;

    [[=clap::long_arg]]
    bool version;

    [[=clap::long_arg]]
    int __number_of_lines;
};

struct ErrDuplicate1 {
    [[=clap::long_arg]]
    bool help;

    [[=clap::long_arg]]
    bool Help;
};

// GCC 16.2 cannot constant-evaluate explicit long names because the annotation
// stores a `const char *` and P2996's reflect_constant rejects it. These cases
// stay in the suite for toolchains that implement it.
#if defined(__GNUC__) && __GNUC__ >= 17
struct OkExplicit {
    [[=clap::long_arg("ver")]]
    bool Version;
};

struct OkExplicitNl {
    [[=clap::long_arg("nl")]]
    int numberOfLines;
};

struct OkFull {
    [[=clap::long_arg]]
    bool help;

    [[=clap::long_arg]]
    bool version;

    [[=clap::long_arg("ver")]]
    bool Version;

    [[=clap::long_arg]]
    int __number_of_lines;

    [[=clap::long_arg("nl")]]
    int numberOfLines;
};

struct ErrDuplicate2 {
    [[=clap::long_arg]]
    bool help;

    [[=clap::long_arg("help")]]
    bool anotherHelp;
};
#endif
// clang-format on

TEST_CASE("long name validation", "[validation][long]") {
    CHECK(valid_long_names(^^OkImplicit));
    CHECK_FALSE(valid_long_names(^^ErrDuplicate1));

#if defined(__GNUC__) && __GNUC__ >= 17
    CHECK(valid_long_names(^^OkExplicit));
    CHECK(valid_long_names(^^OkExplicitNl));
    CHECK(valid_long_names(^^OkFull));
    CHECK_FALSE(valid_long_names(^^ErrDuplicate2));
#endif
}
