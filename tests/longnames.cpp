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

struct OkExplicitUppercase {
    [[=clap::long_arg("Verbose")]]
    bool value;
};

struct OkExplicitUnderscore {
    [[=clap::long_arg("number_of_lines")]]
    int value;
};
// clang-format on

consteval bool long_name_matches(std::meta::info member, std::string_view expected) {
    auto arg = clap::detail::argument(member);
    for (const auto &name : arg.names)
        if (!name.is_short && name.name == expected)
            return true;
    return false;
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
    CHECK(valid_long_names(^^OkExplicitUppercase));
    CHECK(valid_long_names(^^OkExplicitUnderscore));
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

TEST_CASE("long name alphabet and aliases", "[validation][long]") {
    // clang-format off
    struct Allowed {
        [[=clap::long_arg("0.Log_Level-2"), =clap::long_arg("Verbose"),
          =clap::long_arg("verbose")]] int value;
    };
    struct Empty { [[=clap::long_arg("")]] int value; };
    struct Hyphen { [[=clap::long_arg("-name")]] int value; };
    struct Underscore { [[=clap::long_arg("_name")]] int value; };
    struct Dot { [[=clap::long_arg(".name")]] int value; };
    struct Space { [[=clap::long_arg("two words")]] int value; };
    struct Equals { [[=clap::long_arg("name=value")]] int value; };
    struct Slash { [[=clap::long_arg("name/value")]] int value; };
    struct Unicode { [[=clap::long_arg("námé")]] int value; };
    struct Duplicate { [[=clap::long_arg("same"), =clap::long_arg("same")]] int value; };
    // clang-format on
    CHECK(valid_long_names(^^Allowed));
    CHECK(long_name_matches(^^Allowed::value, "0.Log_Level-2"));
    CHECK_FALSE(valid_long_names(^^Empty));
    CHECK_FALSE(valid_long_names(^^Hyphen));
    CHECK_FALSE(valid_long_names(^^Underscore));
    CHECK_FALSE(valid_long_names(^^Dot));
    CHECK_FALSE(valid_long_names(^^Space));
    CHECK_FALSE(valid_long_names(^^Equals));
    CHECK_FALSE(valid_long_names(^^Slash));
    CHECK_FALSE(valid_long_names(^^Unicode));
    CHECK_FALSE(valid_long_names(^^Duplicate));
}
