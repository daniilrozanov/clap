#include <clap/clap.h>

struct Help {};
struct Root {
    [[= clap::subcommand]] std::variant<Help> command;
};

auto probe() { return clap::parse<Root>(0, nullptr); }
