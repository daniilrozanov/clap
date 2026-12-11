#include <clap/parse.h>

#include <variant>

int initialize();

struct Good {};
struct Bad {
    const char *value;
};
struct Root {
    [[= clap::long_arg]] int value = initialize();
    [[= clap::subcommand]] std::variant<Good, Bad> command;
};

static_assert(!noexcept(clap::parse<Root>(0, nullptr)));
