#include <clap/clap.h>

#include "example_main.h"

#include <iostream>
#include <string>
#include <variant>

// 06_help -H                   # Help without selecting a command.
// 06_help export --usage       # Child help without required input.
// 06_help write input.txt --format json
// 06_help --usage --unknown    # Help ignores later input.
// 06_help --unknown --usage    # Earlier error is not hidden.

enum class Format {
    Text[[= clap::description("Human-readable text.")]],
    Json[[= clap::description("Machine-readable JSON.")]]
};

struct[[
    = clap::command_name, = clap::command_name("write"),
    = clap::description("Describe a file export without writing anything.")
]] Export {
    [[ = clap::description("Input to export."), = clap::value_name("FILE") ]] std::string input;

    [[
        = clap::short_arg('o'), = clap::long_arg, = clap::value_name("PATH"),
        = clap::description("Output path; defaults to result.txt.")
    ]] std::string output = "result.txt";

    [[
        = clap::short_arg('f'), = clap::long_arg, = clap::value_name("FORMAT"),
        = clap::description("Output representation; defaults to text.")
    ]] Format format = Format::Text;
};

struct[[= clap::description("Describe input checking without reading the file.")]] Check {
    [[ = clap::value_name("FILE"), = clap::description("Input to check.") ]] std::string input;

    [[ = clap::long_arg, = clap::description("Request strict checks.") ]] bool strict;
};

struct[[= clap::description("Custom help names and generated command documentation.")]] CustomHelp {
    [[ = clap::subcommand, = clap::value_name("ACTION"),
       = clap::description("Operation to describe.") ]] std::variant<Export, Check>
        command;
};

// The list replaces both defaults in every command; explicitly keep --help.
constexpr clap::settings options{
    .help_names = {clap::short_arg('H'), clap::long_arg("usage"), clap::long_arg("help")},
};

int main(int argc, char **argv) {
    if (example::first_arg_is(argc, argv, {"-V", "--about", "--version"})) {
        std::cout << "clap help/version example 1.0\n";
        return 0;
    }
    return example_main<CustomHelp, options>(argc, argv);
}
