#include <clap/clap.h>

#include "example_main.h"

#include <optional>
#include <string>
#include <variant>

// 05_commands work add "Write examples" 2
// 05_commands --verbose work list --all
// 05_commands work rm 42
// 05_commands work                         # Error: a command must be selected.
// 05_commands work list --verbose          # Error: no parent-option fallback.
// 05_commands work add --help

struct Add {
    std::string title;
    std::optional<unsigned> priority; // Optional singles fill left to right.
};

struct List {
    [[ = clap::short_arg('a'), = clap::long_arg ]] bool all;
};

struct[[ = clap::command_name, = clap::command_name("rm") ]] Remove {
    unsigned id;
};

struct[[= clap::command_name("commands")]] Commands {
    // A required single positional parent field is allowed before a selector.
    std::string workspace;

    [[ = clap::short_arg('v'), = clap::long_arg ]] bool verbose;

    // The first alternative is not an implicit selection. For an optional
    // selector use variant<monostate, ...>, as Remote does in 07_git.cpp.
    [[= clap::subcommand]] std::variant<Add, List, Remove> command;
};

int main(int argc, char **argv) { return example_main<Commands>(argc, argv); }
