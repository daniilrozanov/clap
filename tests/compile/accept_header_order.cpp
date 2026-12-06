#include <clap/annotations.h>
#include <clap/clap.h>
#include <clap/detail/argument.h>
#include <clap/help.h>
#include <clap/scan_error.h>
#include <clap/scanner.h>
#include <clap/settings.h>

struct Early {
    int value;
};

// clang-format off
struct Args {
    [[=clap::long_arg]]
    int value = 7;
};
// clang-format on

auto probe() { return clap::parse<Args>(0, nullptr); }
auto early_probe() { return clap::parse<Early>(0, nullptr); }

constexpr clap::scan_error error{clap::scan_error::invalid_literal, "literal"};
static_assert(error.code() == clap::scan_error::invalid_literal);
static_assert(error.msg()[0] == 'l');
