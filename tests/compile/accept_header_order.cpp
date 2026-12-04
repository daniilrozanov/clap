#include <clap/scan_error.h>

#include <clap/annotations.h>
#include <clap/argument.h>

struct Early {
    int value;
};

static_assert([] consteval {
    const clap::detail::argument field(^^Early::value);
    return field.arg_type == ^^int;
}());

#include <clap/clap.h>
#include <clap/settings.h>

#include <span>
#include <string_view>

// clang-format off
struct Args {
    [[=clap::long_arg]]
    int value = 7;
};
// clang-format on

auto probe() { return clap::parse<Args>(std::span<const std::string_view>{}); }
auto early_probe() { return clap::parse<Early>(std::span<const std::string_view>{}); }

constexpr clap::scan_error error{clap::scan_error::invalid_literal, "literal"};
static_assert(error.code() == clap::scan_error::invalid_literal);
static_assert(error.msg()[0] == 'l');
