#include <catch2/catch_test_macros.hpp>

#include <clap/clap.h>

TEST_CASE("to_kebab_case converts identifiers", "[kebab]") {
    using clap::detail::to_kebab_case;

    SECTION("snake_case") {
        CHECK(to_kebab_case("one_two") == "one-two");
        CHECK(to_kebab_case("__one____two") == "one-two");
        CHECK(to_kebab_case("__one____two_") == "one-two");
        CHECK(to_kebab_case("__one____two___") == "one-two");
    }

    SECTION("camelCase and PascalCase") {
        CHECK(to_kebab_case("oneTwo") == "one-two");
        CHECK(to_kebab_case("OneTwo") == "one-two");
        CHECK(to_kebab_case("oneTwoThree") == "one-two-three");
        CHECK(to_kebab_case("one_TwoThree") == "one-two-three");
        CHECK(to_kebab_case("oneTwoTHREE") == "one-two-three");
    }

    SECTION("acronyms and mixed separators") {
        CHECK(to_kebab_case("oneTwoTHREE_four_FIVE_SixSeven") ==
              "one-two-three-four-five-six-seven");
    }

    SECTION("already kebab-case and empty results") {
        CHECK(to_kebab_case("one-two") == "one-two");
        CHECK(to_kebab_case("_") == "");
        CHECK(to_kebab_case("-") == "");
    }

    SECTION("short inputs") {
        CHECK(to_kebab_case("a") == "a");
        CHECK(to_kebab_case("ab") == "ab");
        CHECK(to_kebab_case("abc") == "abc");
        CHECK(to_kebab_case("A") == "a");
        CHECK(to_kebab_case("aA") == "a-a");
        CHECK(to_kebab_case("aBc") == "a-bc");
    }
}
