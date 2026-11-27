#include <catch2/catch_test_macros.hpp>

#include <clap/clap.h>

#include <optional>
#include <string>
#include <vector>

#include "test_checks.hpp"

template <typename T>
using vec = std::vector<T>;

TEST_CASE("argument annotation inference", "[argument][annotations]") {
    using enum clap::detail::argument::Kind;
    using enum clap::detail::argument::NamedSemantic;
    using enum clap::detail::argument::Requirement;
    using enum clap::detail::argument::Appearance;
    using vec_int = std::vector<int>;

    // clang-format off
    struct A {
        [[=clap::long_arg]] int a;
        [[=clap::short_arg]] int b;
        int c;
        std::vector<int> d;
        [[= clap::short_arg]] std::vector<int> e;
        vec<int> f;
        vec_int g;
        int h = 5;
        std::optional<int> i;
    };
    // clang-format on

    CHECK(argument_matches(^^A::a, Named, Value, Required, Single, std::nullopt));
    CHECK(argument_matches(^^A::b, Named, Value, Required, Single, 'b'));
    CHECK(argument_matches(^^A::c, Positional, None, Required, Single, std::nullopt));
    CHECK(argument_matches(^^A::d, Positional, None, Optional, Multiple, std::nullopt));
    CHECK(argument_matches(^^A::e, Named, Value, Optional, Multiple, 'e'));
    CHECK(argument_matches(^^A::f, Positional, None, Optional, Multiple, std::nullopt));
    CHECK(argument_matches(^^A::g, Positional, None, Optional, Multiple, std::nullopt));
    CHECK(argument_matches(^^A::h, Positional, None, Optional, Single, std::nullopt));
    CHECK(argument_matches(^^A::i, Positional, None, Optional, Single, std::nullopt));
}

TEST_CASE("positional multiarg validation", "[validation][positional]") {
    struct OkEmpty {};
    CHECK(valid_positional(^^OkEmpty));

    // clang-format off
    struct OkNoPositional {
        [[=clap::long_arg]] int a;
    };
    // clang-format on
    CHECK(valid_positional(^^OkNoPositional));

    struct OkNoMultiArg {
        int a;
    };
    CHECK(valid_positional(^^OkNoMultiArg));

    struct OkOnlyMultiArg {
        std::vector<int> a;
    };
    CHECK(valid_positional(^^OkOnlyMultiArg));

    struct OkLastMultiArg {
        int a;
        int b;
        std::vector<int> c;
    };
    CHECK(valid_positional(^^OkLastMultiArg));

    struct ErrNotLastMultiArg {
        std::vector<int> a;
        int b;
    };
    CHECK_FALSE(valid_positional(^^ErrNotLastMultiArg));

    struct ErrMoreThan1MultiArg {
        std::vector<int> a;
        std::vector<int> b;
    };
    CHECK_FALSE(valid_positional(^^ErrMoreThan1MultiArg));
}

TEST_CASE("optional positional validation", "[validation][optional]") {
    struct OkEmpty {};
    CHECK(valid_optional(^^OkEmpty));

    struct OkOnlyOptional {
        std::optional<int> i;
    };
    CHECK(valid_optional(^^OkOnlyOptional));

    struct OkOnlyRequired {
        int i;
    };
    CHECK(valid_optional(^^OkOnlyRequired));

    struct OkAfter {
        int i;
        int j{};
    };
    CHECK(valid_optional(^^OkAfter));

    struct Ok2After {
        int i;
        int j{};
        int k{};
    };
    CHECK(valid_optional(^^Ok2After));

    struct ErrOptionalFirst {
        int i{};
        int j;
    };
    CHECK_FALSE(valid_optional(^^ErrOptionalFirst));

    struct ErrOptionalInBetween {
        int i;
        int j{};
        int k;
    };
    CHECK_FALSE(valid_optional(^^ErrOptionalInBetween));
}

// clang-format off
template <typename T>
struct NamedCounter {
    [[=clap::long_arg, =clap::count]] T value;
};
// clang-format on

template <typename T>
consteval bool accepts_counter() {
    return accepts(^^NamedCounter<T>, [](const auto &) {
    });
}

TEST_CASE("countable type currently follows integral", "[argument][count]") {
    CHECK(clap::countable_type<int>);
    CHECK(clap::countable_type<unsigned long long>);
    CHECK(clap::countable_type<bool>);
    CHECK(clap::countable_type<char>);
    CHECK_FALSE(clap::countable_type<float>);
    CHECK_FALSE(clap::countable_type<std::string>);
    CHECK_FALSE(clap::countable_type<std::optional<int>>);
}

TEST_CASE("count annotation validation", "[validation][count]") {
    // clang-format off
    struct PositionalCount {
        [[=clap::count]] int value;
    };
    // clang-format on
    CHECK_FALSE(accepts(^^PositionalCount, [](const auto &) {
    }));

    CHECK(accepts_counter<short>());
    CHECK(accepts_counter<unsigned short>());
    CHECK(accepts_counter<int>());
    CHECK(accepts_counter<unsigned>());
    CHECK(accepts_counter<long>());
    CHECK(accepts_counter<unsigned long>());
    CHECK(accepts_counter<long long>());
    CHECK(accepts_counter<unsigned long long>());

    CHECK_FALSE(accepts_counter<bool>());
    CHECK_FALSE(accepts_counter<char>());
    CHECK_FALSE(accepts_counter<signed char>());
    CHECK_FALSE(accepts_counter<unsigned char>());
    CHECK_FALSE(accepts_counter<wchar_t>());
    CHECK_FALSE(accepts_counter<char8_t>());
    CHECK_FALSE(accepts_counter<char16_t>());
    CHECK_FALSE(accepts_counter<char32_t>());
    CHECK_FALSE(accepts_counter<float>());
    CHECK_FALSE(accepts_counter<double>());
    CHECK_FALSE(accepts_counter<long double>());
    CHECK_FALSE(accepts_counter<std::string>());
    CHECK_FALSE(accepts_counter<std::optional<unsigned>>());
    CHECK_FALSE(accepts_counter<std::optional<bool>>());
    CHECK_FALSE(accepts_counter<std::vector<int>>());
    CHECK_FALSE(accepts_counter<std::vector<bool>>());

    enum class IntegerEnum : unsigned {
    };
    struct IntegerLike {
        explicit IntegerLike(int) {}
        IntegerLike &operator++() { return *this; }
    };
    CHECK_FALSE(accepts_counter<IntegerEnum>());
    CHECK_FALSE(accepts_counter<IntegerLike>());
}
