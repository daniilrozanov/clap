#include <clap/clap.h>

// Constant actions follow copy-initialization, so narrowing numeric conversions are allowed.
// clang-format off
struct Args { [[=clap::long_arg("value", -1)]] unsigned value; };
// clang-format on

auto probe() { return clap::parse<Args>(0, nullptr); }
