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

struct OkLongExplicit {
    [[=clap::long_arg("this-name-is-longer-than-the-small-string-buffer")]]
    bool value;
};

struct ErrExplicitDuplicate {
    [[=clap::long_arg("verbose")]]
    bool first;

    [[=clap::long_arg("verbose")]]
    bool second;
};

struct ErrExplicitUppercase {
    [[=clap::long_arg("Verbose")]]
    bool value;
};

struct ErrExplicitUnderscore {
    [[=clap::long_arg("number_of_lines")]]
    int value;
};
// clang-format on

consteval bool long_name_matches(std::meta::info member, std::string_view expected) {
    auto arg = clap::detail::argument(member);
    return arg.longname.has_value() && *arg.longname == expected;
}

TEST_CASE("long name validation", "[validation][long]") {
    CHECK(valid_long_names(^^OkImplicit));
    CHECK_FALSE(valid_long_names(^^ErrDuplicate1));

    CHECK(valid_long_names(^^OkExplicit));
    CHECK(valid_long_names(^^OkExplicitNl));
    CHECK(valid_long_names(^^OkFull));
    CHECK_FALSE(valid_long_names(^^ErrDuplicate2));
    CHECK(valid_long_names(^^OkLongExplicit));
    CHECK_FALSE(valid_long_names(^^ErrExplicitDuplicate));
    CHECK_FALSE(valid_long_names(^^ErrExplicitUppercase));
    CHECK_FALSE(valid_long_names(^^ErrExplicitUnderscore));
}

TEST_CASE("long name extraction", "[argument][long]") {
    CHECK(long_name_matches(^^OkImplicit::__number_of_lines, "number-of-lines"));
    CHECK(long_name_matches(^^OkExplicit::Version, "ver"));
    CHECK(long_name_matches(^^OkExplicitNl::numberOfLines, "nl"));
    CHECK(long_name_matches(^^OkFull::help, "help"));
    CHECK(long_name_matches(^^OkFull::Version, "ver"));
    CHECK(long_name_matches(^^OkFull::numberOfLines, "nl"));
    CHECK(long_name_matches(^^OkLongExplicit::value,
                            "this-name-is-longer-than-the-small-string-buffer"));
}
