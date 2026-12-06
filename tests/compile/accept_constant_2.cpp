#include <clap/clap.h>

#include <optional>

// Constant actions follow copy-initialization, so narrowing numeric conversions are allowed.
// clang-format off
struct Args {
    [[=clap::short_arg('p', 3.14)]] std::optional<float> precision;
};
// clang-format on

auto probe() { return clap::parse<Args>(0, nullptr); }
