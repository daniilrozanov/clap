#include <clap/parse.h>

#include <variant>
#include <vector>

struct Child {
    [[= clap::delimiter("::")]] std::vector<int> values;
};

struct Root {
    [[= clap::subcommand]] std::variant<std::monostate, Child> command;
};

static_assert(!noexcept(clap::parse<Root, clap::settings{.delimiter = clap::no_delim}>(0, nullptr)));
