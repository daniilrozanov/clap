#include <clap/annotations.h>
#include <clap/argument.h>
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
