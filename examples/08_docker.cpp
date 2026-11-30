#include <clap/clap.h>

#include "example_main.h"

#include <optional>
#include <string>
#include <variant>
#include <vector>

// Parsing-only subset, not a Docker client. Nothing connects to a daemon.
// 08_docker ps -aq --filter status=exited
// 08_docker build -t demo:latest -t demo:v1 --build-arg MODE=release .
// 08_docker run --rm -it -h demo -e MODE=test -p 8080:80 --pull never alpine sh -c "echo hi"
// 08_docker run alpine --help              # Raw child command, NOT Docker help.
// 08_docker run --help                     # Help before the image.

enum class PullPolicy {
    Always[[= clap::enum_name("always")]],
    Missing[[= clap::enum_name("missing")]],
    Never[[= clap::enum_name("never")]]
};

struct Run {
    [[ = clap::short_arg('d'), = clap::long_arg ]] bool detach;

    [[ = clap::short_arg('i'), = clap::long_arg ]] bool interactive;

    [[ = clap::short_arg('t'), = clap::long_arg ]] bool tty;

    [[= clap::long_arg("rm")]] bool remove;

    [[ = clap::short_arg('h'), = clap::long_arg ]] std::string hostname = "";

    [[= clap::long_arg]] std::string name = "";

    [[ = clap::short_arg('e'), = clap::long_arg("env") ]] std::vector<std::string> environment;

    [[ = clap::short_arg('p'), = clap::long_arg ]] std::vector<std::string> publish;

    [[ = clap::short_arg('v'), = clap::long_arg ]] std::vector<std::string> volume;

    [[= clap::long_arg]] PullPolicy pull = PullPolicy::Missing;

    std::string image;

    // Once image is filled, EVERYTHING remaining is data, including --help,
    // --rm, and --. Docker options therefore belong before image.
    [[= clap::remainder]] std::vector<std::string> command;
};

struct Build {
    [[ = clap::short_arg('t'), = clap::long_arg ]] std::vector<std::string> tag;

    [[ = clap::short_arg('f'), = clap::long_arg ]] std::optional<std::string> file;

    [[= clap::long_arg]] std::vector<std::string> buildArg;

    // An English "no-" prefix does not infer a false action.
    [[= clap::long_arg("no-cache")]] bool noCache;

    [[= clap::long_arg]] bool pull;

    [[ = clap::short_arg('q'), = clap::long_arg ]] bool quiet;

    std::string context; // PATH, URL, or "-" (stdin is not read by this example).
};

struct Ps {
    [[ = clap::short_arg('a'), = clap::long_arg ]] bool all;

    [[ = clap::short_arg('q'), = clap::long_arg ]] bool quiet;

    [[ = clap::short_arg('f'), = clap::long_arg ]] std::vector<std::string> filter;

    [[ = clap::short_arg('n'), = clap::long_arg ]] int last = -1;
};

struct[[
    = clap::command_name("docker"),
    = clap::description("Parsing-only subset of Docker: run, build, ps.")
]] Docker {
    // Keep this subset command-local: Docker's inherited global options cannot
    // be represented by clap's disjoint parent/child option scopes.
    [[= clap::subcommand]] std::variant<Run, Build, Ps> command;
};

constexpr clap::settings options{
    // Docker reserves -h for run --hostname; help is long-only everywhere.
    .help_names = {clap::long_arg("help")},
    .version = "clap Docker CLI example (not Docker)",
    .version_names = {clap::short_arg('v'), clap::long_arg("version")},
};

int main(int argc, char **argv) { return example_main<Docker, options>(argc, argv); }
