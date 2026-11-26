#include <clap/clap.h>

template <typename T>
using vec = std::vector<T>;

consteval void test_arg_annotations() {
    using clap::detail::argument;
    using enum argument::Kind;
    using enum argument::NamedSemantic;
    using enum argument::Requirement;
    using enum argument::Appearance;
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

    static_assert(argument(^^A::a).kind == Named);
    static_assert(argument(^^A::a).named_semantic == Value);
    static_assert(argument(^^A::a).requirement == Required);
    static_assert(argument(^^A::a).appearance == Single);

    static_assert(argument(^^A::b).kind == Named);
    static_assert(argument(^^A::b).named_semantic == Value);
    static_assert(argument(^^A::b).requirement == Required);
    static_assert(argument(^^A::b).appearance == Single);

    static_assert(argument(^^A::c).kind == Positional);
    static_assert(argument(^^A::c).named_semantic == None);
    static_assert(argument(^^A::c).requirement == Required);
    static_assert(argument(^^A::c).appearance == Single);

    static_assert(argument(^^A::d).kind == Positional);
    static_assert(argument(^^A::d).named_semantic == None);
    static_assert(argument(^^A::d).requirement == Optional);
    static_assert(argument(^^A::d).appearance == Multiple);

    static_assert(argument(^^A::e).kind == Named);
    static_assert(argument(^^A::e).named_semantic == Value);
    static_assert(argument(^^A::e).requirement == Optional);
    static_assert(argument(^^A::e).appearance == Multiple);

    static_assert(argument(^^A::f).kind == Positional);
    static_assert(argument(^^A::f).named_semantic == None);
    static_assert(argument(^^A::f).requirement == Optional);
    static_assert(argument(^^A::f).appearance == Multiple);

    static_assert(argument(^^A::g).kind == Positional);
    static_assert(argument(^^A::g).named_semantic == None);
    static_assert(argument(^^A::g).requirement == Optional);
    static_assert(argument(^^A::g).appearance == Multiple);

    static_assert(argument(^^A::h).kind == Positional);
    static_assert(argument(^^A::h).named_semantic == None);
    static_assert(argument(^^A::h).requirement == Optional);
    static_assert(argument(^^A::h).appearance == Single);

    static_assert(argument(^^A::i).kind == Positional);
    static_assert(argument(^^A::i).named_semantic == None);
    static_assert(argument(^^A::i).requirement == Optional);
    static_assert(argument(^^A::i).appearance == Single);
}

consteval bool is_valid_positional(std::meta::info type) {
    using namespace std::meta;
    bool result = true;
    try {
        clap::detail::validate_positional_multiargs(
            nonstatic_data_members_of(type, access_context::current()) |
            std::ranges::to<std::vector<clap::detail::argument>>());
    } catch (std::meta::exception &) {
        result = false;
        // throw;
    }
    return result;
}

void test_positional_multiarg_validation() {
    using namespace std::meta;

    struct OkEmpty {};
    static_assert(is_valid_positional(^^OkEmpty));

    struct OkNoPositional {
        [[= clap::long_arg]] int a;
    };
    static_assert(is_valid_positional(^^OkNoPositional));

    struct OkNoMultiArg {
        int a;
    };
    static_assert(is_valid_positional(^^OkNoMultiArg));

    struct OkOnlyMultiArg {
        std::vector<int> a;
    };
    static_assert(is_valid_positional(^^OkOnlyMultiArg));

    struct OkLastMultiArg {
        int a;
        int b;
        std::vector<int> c;
    };
    static_assert(is_valid_positional(^^OkLastMultiArg));

    struct ErrNotLastMultiArg {
        std::vector<int> a;
        int b;
    };
    static_assert(not is_valid_positional(^^ErrNotLastMultiArg));

    struct ErrMoreThan1MultiArg {
        std::vector<int> a;
        std::vector<int> b;
    };
    static_assert(not is_valid_positional(^^ErrMoreThan1MultiArg));
}

consteval bool is_valid_optional(std::meta::info type) {
    using namespace std::meta;
    bool result = true;
    try {
        clap::detail::validate_optional_positional_args(
            nonstatic_data_members_of(type, access_context::current()) |
            std::ranges::to<std::vector<clap::detail::argument>>());
    } catch (std::meta::exception &) {
        result = false;
    }
    return result;
}

void test_optional_positional_args() {
    using namespace clap::detail;
    struct OkEmpty {};
    static_assert(is_valid_optional(^^OkEmpty));

    struct OkOnlyOptional {
        std::optional<int> i;
    };
    static_assert(is_valid_optional(^^OkOnlyOptional));

    struct OkOnlyRequired {
        int i;
    };
    static_assert(is_valid_optional(^^OkOnlyRequired));

    struct OkAfter {
        int i;
        int j{};
    };
    static_assert(is_valid_optional(^^OkAfter));

    struct Ok2After {
        int i;
        int j{};
        int k{};
    };
    static_assert(is_valid_optional(^^Ok2After));

    struct ErrOptionalFirst {
        int i{};
        int j;
    };
    static_assert(not is_valid_optional(^^ErrOptionalFirst));

    struct ErrOptionalInBetween {
        int i;
        int j{};
        int k;
    };
    static_assert(not is_valid_optional(^^ErrOptionalInBetween));
    // Test with multiargs since it is optional
};
