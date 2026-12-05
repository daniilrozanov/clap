#include <clap/clap.h>

constexpr clap::settings options{.help_names = {}};
struct Args {};
auto probe() { return clap::parse<Args, options>(0, nullptr); }
