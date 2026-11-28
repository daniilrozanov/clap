#include <catch2/catch_test_macros.hpp>

#include <clap/clap.h>

#include "test_checks.hpp"

// clang-format off
struct Ok {
    [[=clap::short_arg]]
    int help;

    [[=clap::short_arg]]
    char version;

    [[=clap::short_arg('V')]]
    bool verbose;

    [[=clap::short_arg('f')]]
    float _file;
};

struct ErrDuplicate1 {
    [[=clap::short_arg]]
    char version;

    [[=clap::short_arg]]
    bool verbose;
};

struct ErrDuplicate2 {
    [[=clap::short_arg]]
    char version;

    [[=clap::short_arg('v')]]
    bool help;
};

struct ErrDeniedSymbol {
    [[=clap::short_arg]]
    char _foo;
};

struct ErrDigit {
    [[=clap::short_arg('1')]]
    int value;
};
// clang-format on

TEST_CASE("short name validation", "[validation][short]") {
    CHECK(valid_short_names(^^Ok));
    CHECK_FALSE(valid_short_names(^^ErrDuplicate1));
    CHECK_FALSE(valid_short_names(^^ErrDuplicate2));
    CHECK_FALSE(valid_short_names(^^ErrDeniedSymbol));
    CHECK_FALSE(valid_short_names(^^ErrDigit));
}

TEST_CASE("short aliases are case-sensitive and separate from long names", "[validation][short]") {
    // clang-format off
    struct Allowed {
        [[=clap::short_arg('a'), =clap::short_arg('A'), =clap::long_arg("a")]] int value;
    };
    struct Duplicate { [[=clap::short_arg('a'), =clap::short_arg('a')]] int value; };
    struct Unicode { [[=clap::short_arg('\x80')]] int value; };
    // clang-format on
    CHECK(valid_short_names(^^Allowed));
    CHECK(valid_long_names(^^Allowed));
    CHECK_FALSE(valid_short_names(^^Duplicate));
    CHECK_FALSE(valid_short_names(^^Unicode));
}
