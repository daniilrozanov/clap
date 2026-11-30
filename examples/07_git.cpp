#include <clap/clap.h>

#include "example_main.h"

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
// 07_git -v                               # Git's ROOT -v means version!

struct Status {
    [[ = clap::short_arg('s'), = clap::long_arg("short") ]] bool shortFormat;

    [[ = clap::short_arg('b'), = clap::long_arg ]] bool branch;

    [[ = clap::short_arg('v'), = clap::long_arg, = clap::count ]] unsigned verbose;

    std::vector<std::string> pathspec;
};

struct Add {
    [[ = clap::short_arg('n'), = clap::long_arg ]] bool dryRun;

    [[ = clap::short_arg('f'), = clap::long_arg ]] bool force;

    [[
        = clap::short_arg('A'), = clap::long_arg, = clap::long_arg("no-ignore-removal"),
        = clap::long_arg("no-all", false), = clap::long_arg("ignore-removal", false)
    ]] std::optional<bool>
        all;

    [[ = clap::short_arg('v'), = clap::long_arg ]] bool verbose;

    std::vector<std::string> pathspec;
};

struct Commit {
    [[ = clap::short_arg('a'), = clap::long_arg ]] bool all;

    // Real Git concatenates these as paragraphs; retain their values in order.
    [[ = clap::short_arg('m'), = clap::long_arg,
       = clap::value_name("MSG") ]] std::vector<std::string>
        message;

    [[= clap::long_arg]] bool amend;

    [[ = clap::long_arg, = clap::negative_names(true) ]] std::optional<bool> edit;

    [[ = clap::short_arg('q'), = clap::long_arg ]] bool quiet;

    [[ = clap::short_arg('v'), = clap::long_arg, = clap::count ]] unsigned verbose;
};

namespace remote {

struct Add {
    [[ = clap::short_arg('f'), = clap::long_arg ]] bool fetch;

    [[ = clap::short_arg('t'), = clap::long_arg("track"),
       = clap::value_name("BRANCH") ]] std::vector<std::string>
        branches;

    [[ = clap::long_arg, = clap::negative_names(true) ]] std::optional<bool> tags;

    std::string name;
    std::string url;
};

struct[[ = clap::command_name, = clap::command_name("rm") ]] Remove {
    std::string name;
};

} // namespace remote

struct Remote {
    [[ = clap::short_arg('v'),
       = clap::long_arg ]] bool verbose; // Belongs before the nested selector.

    [[= clap::subcommand]] std::variant<std::monostate, remote::Add, remote::Remove> command;
};

struct[[
    = clap::command_name("git"),
    = clap::description("Parsing-only subset of Git: status, add, commit, remote.")
]] Git {
    // Retain repeated -C values; real Git resolves them successively.
    [[ = clap::short_arg('C'), = clap::value_name("PATH") ]] std::vector<std::string> directories;

    [[ = clap::short_arg('c'), = clap::value_name("NAME=VALUE") ]] std::vector<std::string> config;

    [[
        = clap::short_arg('p'), = clap::long_arg("paginate"), = clap::short_arg('P', false),
        = clap::long_arg("no-pager", false)
    ]] std::optional<bool>
        paginate;

    [[= clap::subcommand]] std::variant<Status, Add, Commit, Remote> command;
};

constexpr clap::settings options{
    .version = "clap Git CLI example (not Git)",
    .version_names = {clap::short_arg('v'), clap::long_arg("version")},
};

int main(int argc, char **argv) { return example_main<Git, options>(argc, argv); }
