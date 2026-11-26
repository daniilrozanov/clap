#include <clap/clap.h>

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
