#include <clap/annotations.h>
#include <clap/parse.h>

#include <variant>
#include <vector>

struct child {};

struct args {
    std::vector<int> values;
    int tail;
    [[= clap::subcommand]] std::variant<child> command;
};

auto probe() { return clap::parse<args>(0, nullptr); }
