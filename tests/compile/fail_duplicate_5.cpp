#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::long_arg]] std::optional<int> retryCount;
    [[=clap::long_arg("retry-count", 3), =clap::short_arg('r')]] int retries;
};
// clang-format on

constexpr clap::settings options{.on_repeat = clap::repeat_policy::error};
auto probe() { return clap::parse<Bad, options>(0, nullptr); }
