#include <clap/clap.h>

struct Child {};
// clang-format off
struct Bad { [[=clap::subcommand]] std::variant<Child> command = Child{}; };
// clang-format on

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
