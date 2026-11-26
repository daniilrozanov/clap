#include <clap/clap.h>

consteval bool is_valid(std::meta::info type) {
    using namespace std::meta;
    bool result = true;
    try {
        clap::detail::validate_long_names(
            nonstatic_data_members_of(type, access_context::current()) |
            std::ranges::to<std::vector<clap::detail::argument>>());
    } catch (std::meta::exception &) {
        result = false;
        throw;
    }
    return result;
}

// clang-format off
struct Ok {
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

static_assert(is_valid(^^Ok));

struct ErrDuplicate1 {
    [[=clap::long_arg]]
    bool help;

    [[=clap::long_arg]]
    bool Help;
};

static_assert(not is_valid(^^ErrDuplicate1));

struct ErrDuplicate2 {
    [[=clap::long_arg]]
    bool help;

    [[=clap::long_arg("help")]]
    bool anotherHelp;
};

static_assert(not is_valid(^^ErrDuplicate2));
