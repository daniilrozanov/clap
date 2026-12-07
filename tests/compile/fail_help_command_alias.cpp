#include <clap/clap.h>

struct[[ = clap::command_name("run"), = clap::command_name("help") ]] Run {};
struct Branch {
    [[= clap::subcommand]] std::variant<Run> command;
};
struct Root {
    [[= clap::subcommand]] std::variant<std::monostate, Branch> command;
};

constexpr bool probe = noexcept(clap::parse<Root>(0, nullptr));
