#include <clap/clap.h>

// clang-format off
struct Bad {
    [[=clap::short_arg, =clap::long_arg]] std::string output;
    [[=clap::short_arg('o'), =clap::long_arg("offset")]] int offset;
};
// clang-format on

constexpr clap::settings options{.on_repeat = clap::repeat_policy::error};
auto probe() { return clap::parse<Bad, options>(0, nullptr); }
