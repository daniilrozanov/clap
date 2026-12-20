#include <clap/parse.h>

#include <variant>

struct good {};
struct invalid {
    const char *value;
};
struct bad {
    [[= clap::flatten]] invalid nested;
};
struct selection {
    [[= clap::subcommand]] std::variant<good, bad> command;
};
struct root {
    [[= clap::flatten]] selection nested;
};

static_assert(noexcept(clap::parse<root>(0, nullptr)));
