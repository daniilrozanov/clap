#include <clap/clap.h>

constexpr clap::settings options{.help_names = {clap::long_arg("help", true)}};
struct Args {};
auto probe() { return clap::parse<Args, options>(std::span<const std::string_view>{}); }
