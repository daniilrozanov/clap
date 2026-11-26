#include <clap/clap.h>

consteval bool is_valid(std::meta::info type) {
    using namespace std::meta;
    bool result = true;
    try {
        clap::detail::validate_short_names(
            nonstatic_data_members_of(type, access_context::current()) |
            std::ranges::to<std::vector<clap::detail::argument>>());
    } catch (std::meta::exception &) {
        result = false;
    }
    return result;
}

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
static_assert(is_valid(^^Ok));

struct ErrDuplicate1 {
    [[=clap::short_arg]]
    char version;

    [[=clap::short_arg]]
    bool verbose;
};
static_assert(not is_valid(^^ErrDuplicate1));

struct ErrDuplicate2 {
    [[=clap::short_arg]]
    char version;

    [[=clap::short_arg('v')]]
    bool help;
};
static_assert(not is_valid(^^ErrDuplicate2));

struct ErrDeniedSymbol {
    [[=clap::short_arg]]
    char _foo;
};
static_assert(not is_valid(^^ErrDeniedSymbol));

int main() {}
