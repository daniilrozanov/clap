#pragma once

#include <clap/clap.h>

namespace api_fixture {

// Shared between translation units to test promoted annotation/settings storage.
// clang-format off
struct Args {
    [[=clap::long_arg("a-name-longer-than-the-small-string-optimization-buffer"),
      =clap::long_arg("set-default", 42)]] int value = 7;
};
// clang-format on

inline constexpr clap::settings options{
    .help_names = {clap::short_arg('H'), clap::long_arg("usage")},
    .version = "a version string longer than the small-string-optimization buffer",
};

clap::parse_result<Args> parse_elsewhere();

} // namespace api_fixture
