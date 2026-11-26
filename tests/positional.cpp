#include <clap/clap.h>

consteval bool is_valid_positional(std::meta::info type) {
    using namespace std::meta;
    bool result = true;
    try {
        clap::detail::validate_positional_multiargs(
            nonstatic_data_members_of(type, access_context::current()) |
            std::ranges::to<std::vector<clap::detail::argument>>());
    } catch (std::meta::exception &) {
        result = false;
    }
    return result;
}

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
