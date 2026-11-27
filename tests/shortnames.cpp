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
// clang-format on

TEST_CASE("short name validation", "[validation][short]") {
    CHECK(valid_short_names(^^Ok));
    CHECK_FALSE(valid_short_names(^^ErrDuplicate1));
    CHECK_FALSE(valid_short_names(^^ErrDuplicate2));
    CHECK_FALSE(valid_short_names(^^ErrDeniedSymbol));
}
