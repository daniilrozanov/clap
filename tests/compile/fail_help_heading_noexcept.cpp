#include <clap/parse.h>

#include <variant>

struct child {
    enum class value {
        item[[= clap::help_heading("Invalid")]]
    };
    value input;
};
struct args {
    [[= clap::subcommand]] std::variant<std::monostate, child> command;
};

static_assert(noexcept(clap::parse<args>(0, nullptr)));
