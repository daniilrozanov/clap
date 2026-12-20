#include <clap/clap.h>

#include "example_main.h"

#include <iostream>
#include <optional>
#include <string>
#include <variant>
#include <vector>

// Parsing-only subset, not a Git implementation. See README.md for references
// and deliberate differences. No repository is inspected or changed.
// 07_git -C repo -c color.ui=never status -sb
// 07_git add -n --force -- --draft.txt
// 07_git commit -am "Add examples" -m "Document each feature." --amend -vv
// 07_git remote -v
// 07_git remote add -f -t main --no-tags origin https://example.com/repo.git
// 07_git remote rm origin
// 07_git -v                               # A leading -v prints the version.

struct[[ = clap::description("Show the working tree status"), = clap::help_heading("Inspect the working tree:") ]]
    Status {
    [[
        = clap::short_arg('s'), = clap::long_arg("short"), = clap::description("show status concisely"),
        = clap::help_heading("Output options:")
    ]] bool shortFormat;

    [[
        = clap::short_arg('b'), = clap::long_arg, = clap::description("show branch information"),
        = clap::help_heading("Output options:")
    ]] bool branch;

    [[
        = clap::short_arg('v'), = clap::long_arg, = clap::count, = clap::description("be verbose"),
        = clap::help_heading("Output options:")
    ]] unsigned verbose;

    [[= clap::value_name("<pathspec>")]] std::vector<std::string> pathspec;
};

struct[[ = clap::description("Add file contents to the index"), = clap::help_heading("Record changes:") ]] Add {
    [[
        = clap::short_arg('n'), = clap::long_arg, = clap::description("dry run"),
        = clap::help_heading("Selection options:")
    ]] bool dryRun;

    [[
        = clap::short_arg('f'), = clap::long_arg, = clap::description("allow adding otherwise ignored files"),
        = clap::help_heading("Selection options:")
    ]] bool force;

    [[
        = clap::short_arg('A'), = clap::long_arg, = clap::long_arg("no-ignore-removal"),
        = clap::long_arg("no-all", false), = clap::long_arg("ignore-removal", false),
        = clap::description("add changes from all tracked and untracked files"),
        = clap::help_heading("Selection options:")
    ]] std::optional<bool>
        all;

    [[
        = clap::short_arg('v'), = clap::long_arg, = clap::description("be verbose"),
        = clap::help_heading("Output options:")
    ]] bool verbose;

    [[= clap::value_name("<pathspec>")]] std::vector<std::string> pathspec;
};

struct[[ = clap::description("Record changes to the repository"), = clap::help_heading("Record changes:") ]] Commit {
    [[
        = clap::short_arg('a'), = clap::long_arg, = clap::description("stage modified and deleted tracked files"),
        = clap::help_heading("Commit options:")
    ]] bool all;

    [[
        = clap::short_arg('m'), = clap::long_arg, = clap::value_name("<message>"),
        = clap::description("commit message; repeat for separate paragraphs"),
        = clap::help_heading("Message options:")
    ]] std::vector<std::string>
        message;

    [[ = clap::long_arg, = clap::description("amend previous commit"),
       = clap::help_heading("Commit options:") ]] bool amend;

    [[
        = clap::short_arg('e'), = clap::long_arg, = clap::negative_names(true),
        = clap::description("edit the commit message"), = clap::help_heading("Message options:")
    ]] std::optional<bool>
        edit;

    [[
        = clap::short_arg('q'), = clap::long_arg, = clap::description("suppress summary after successful commit"),
        = clap::help_heading("Output options:")
    ]] bool quiet;

    [[
        = clap::short_arg('v'), = clap::long_arg, = clap::count,
        = clap::description("show diff in commit message template"), = clap::help_heading("Output options:")
    ]] unsigned verbose;
};

namespace remote {

struct[[ = clap::description("Add a remote"), = clap::help_heading("Remote configuration:") ]] Add {
    [[
        = clap::short_arg('f'), = clap::long_arg, = clap::description("fetch the remote branches"),
        = clap::help_heading("Fetch options:")
    ]] bool fetch;

    [[
        = clap::short_arg('t'), = clap::long_arg("track"), = clap::value_name("<branch>"),
        = clap::description("branch to track"), = clap::help_heading("Fetch options:")
    ]] std::vector<std::string>
        branches;

    [[
        = clap::long_arg, = clap::negative_names(true),
        = clap::description("import all tags and associated objects when fetching"),
        = clap::help_heading("Fetch options:")
    ]] std::optional<bool>
        tags;

    [[= clap::value_name("<name>")]] std::string name;
    [[= clap::value_name("<url>")]] std::string url;
};

struct[[
    = clap::command_name, = clap::command_name("rm"), = clap::description("Remove a remote"),
    = clap::help_heading("Remote configuration:")
]] Remove {
    [[= clap::value_name("<name>")]] std::string name;
};

} // namespace remote

struct[[ = clap::description("Manage set of tracked repositories"), = clap::help_heading("Collaborate:") ]] Remote {
    [[
        = clap::short_arg('v'), = clap::long_arg, = clap::description("be verbose; show remote url after name"),
        = clap::help_heading("Output options:")
    ]] bool verbose; // Belongs before the nested selector.

    [[= clap::subcommand]] std::variant<std::monostate, remote::Add, remote::Remove> command;
};

struct repository_options {
    [[
        = clap::short_arg('C'), = clap::value_name("<path>"),
        = clap::description("run as if git was started in this directory")
    ]] std::vector<std::string>
        path;

    [[
        = clap::short_arg('c'), = clap::value_name("<name>[=<value>]"),
        = clap::description("pass a configuration parameter to the command")
    ]] std::vector<std::string>
        config;
};

struct[[ = clap::command_name("git"), = clap::description("Parsing-only subset of Git: status, add, commit, remote.") ]]
    Git {
    [[ = clap::flatten, = clap::help_heading("Repository options:") ]] repository_options repository;

    [[
        = clap::short_arg('p'), = clap::long_arg("paginate"), = clap::short_arg('P', false),
        = clap::long_arg("no-pager", false), = clap::description("pipe output into a pager"),
        = clap::help_heading("Output options:")
    ]] std::optional<bool>
        paginate;

    [[= clap::subcommand]] std::variant<Status, Add, Commit, Remote> command;
};

constexpr clap::settings options{.delimiter = clap::no_delim};

constexpr clap::default_help help{
    .options =
        {
            .usage = clap::usage::detailed,
            .options = {.title = "General options:"},
            .show_arguments = false,
            .show_properties = false,
        },
};

int main(int argc, char **argv) {
    if (example::first_arg_is(argc, argv, {"-v", "--version"})) {
        std::cout << "clap Git CLI example (not Git)\n";
        return 0;
    }
    return example_main<Git, options, help>(argc, argv);
}
