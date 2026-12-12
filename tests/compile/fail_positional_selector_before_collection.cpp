#include <clap/annotations.h>
#include <clap/parse.h>

#include <variant>
#include <vector>

struct child {};

struct args {
    [[= clap::subcommand]] std::variant<child> command;
    std::vector<int> values;
};

auto probe() { return clap::parse<args>(0, nullptr); }
