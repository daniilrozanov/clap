#include <clap/clap.h>

#include "example_main.h"

#include <string>
#include <variant>

// 06_help_and_version -H                   # Help without selecting a command.
// 06_help_and_version export --usage       # Child help without required input.
// 06_help_and_version write input.txt --format json
// 06_help_and_version -V
// 06_help_and_version --about
// 06_help_and_version --usage --unknown    # Help ignores later input.
// 06_help_and_version --unknown --usage    # Earlier error is not hidden.

enum class Format {
    Text[[ = clap::enum_name("text"), = clap::description("Human-readable text.") ]],
    Json[[ = clap::enum_name("json"), = clap::description("Machine-readable JSON.") ]]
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

struct[[
    = clap::command_name("help-and-version"),
    = clap::description("Custom help/version names and generated command documentation.")
]] HelpAndVersion {
    [[
        = clap::subcommand, = clap::value_name("ACTION"),
        = clap::description("Operation to describe.")
    ]] std::variant<Export, Check>
        command;
};

// Name lists replace the defaults: explicitly keep --help and --version.
// -h is no longer help. Custom help names apply to children; version is root-only.
constexpr clap::settings options{
    .help_names = {clap::short_arg('H'), clap::long_arg("usage"), clap::long_arg("help")},
    .version = "clap help/version example 1.0",
    .version_names = {clap::short_arg('V'), clap::long_arg("about"), clap::long_arg("version")},
};

int main(int argc, char **argv) { return example_main<HelpAndVersion, options>(argc, argv); }
