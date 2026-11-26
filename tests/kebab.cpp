#include <clap/clap.h>
#include <cassert>
#include <print>

int main() {
    using clap::detail::to_kebab_case;

    assert("one-two" == to_kebab_case("one_two"));
    assert("one-two" == to_kebab_case("oneTwo"));
    assert("one-two" == to_kebab_case("OneTwo"));
    assert("one-two" == to_kebab_case("__one____two"));
    assert("one-two" == to_kebab_case("__one____two_"));
    assert("one-two" == to_kebab_case("__one____two___"));
    assert("one-two" == to_kebab_case("one-two"));
    assert("one-two-three" == to_kebab_case("oneTwoThree"));
    assert("one-two-three" == to_kebab_case("one_TwoThree"));
    assert("one-two-three" == to_kebab_case("oneTwoTHREE"));
    assert("one-two-three-four-five-six-seven" == to_kebab_case("oneTwoTHREE_four_FIVE_SixSeven"));
    assert("" == to_kebab_case("_"));
    assert("" == to_kebab_case("-"));
    assert("a" == to_kebab_case("a"));
    assert("ab" == to_kebab_case("ab"));
    assert("abc" == to_kebab_case("abc"));
    assert("a" == to_kebab_case("A"));
    assert("a-a" == to_kebab_case("aA"));
    assert("a-bc" == to_kebab_case("aBc"));
}
