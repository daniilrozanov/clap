#include <clap/clap.h>

#include "example_main.h"

#include <iostream>
#include <optional>
#include <string>
#include <variant>
#include <vector>

// Parsing-only subset, not a Docker client.
// 08_docker ps -aq --filter status=exited
// 08_docker build -t demo:latest -t demo:v1 --build-arg MODE=release .
// 08_docker run --rm -it -h demo -e MODE=test -p 8080:80 --pull never alpine sh -c "echo hi"
// 08_docker run alpine --help              # Raw child command, NOT Docker help.
// 08_docker run --help                     # Help before the image.

enum class PullPolicy {
    Always,
    Missing,
    Never
};

struct[[= clap::description("Create and run a new container from an image")]] Run {
    [[
        = clap::short_arg('d'), = clap::long_arg,
        = clap::description("Run container in background and print container ID")
    ]] bool detach;

    [[ = clap::short_arg('i'), = clap::long_arg,
       = clap::description("Keep STDIN open even if not attached") ]] bool interactive;

    [[ = clap::short_arg('t'), = clap::long_arg, = clap::description("Allocate a pseudo-TTY") ]] bool tty;

    [[
        = clap::long_arg("rm"),
        = clap::description(
            "Automatically remove the container and its associated anonymous volumes when it exits")
    ]] bool remove;

    [[
        = clap::short_arg('h'), = clap::long_arg, = clap::value_name("string"),
        = clap::description("Container host name")
    ]] std::string hostname = "";

    [[ = clap::long_arg, = clap::value_name("string"),
       = clap::description("Assign a name to the container") ]] std::string name = "";

    [[
        = clap::short_arg('e'), = clap::long_arg("env"), = clap::value_name("list"),
        = clap::description("Set environment variables")
    ]] std::vector<std::string>
        environment;

    [[
        = clap::short_arg('p'), = clap::long_arg, = clap::value_name("list"),
        = clap::description("Publish a container's port(s) to the host")
    ]] std::vector<std::string>
        publish;

    [[
        = clap::short_arg('v'), = clap::long_arg, = clap::value_name("list"),
        = clap::description("Bind mount a volume")
    ]] std::vector<std::string>
        volume;

    [[
        = clap::long_arg, = clap::value_name("string"),
        = clap::description("Pull image before running (default: missing)")
    ]] PullPolicy pull = PullPolicy::Missing;

    std::string image;

    // Once image is filled, EVERYTHING remaining is data, including --help,
    // --rm, and --. Docker options therefore belong before image.
    [[= clap::remainder]] std::vector<std::string> command;
};

struct[[= clap::description("Build an image from a Dockerfile")]] Build {
    [[
        = clap::short_arg('t'), = clap::long_arg, = clap::value_name("list"),
        = clap::description("Name and optionally a tag in the 'name:tag' format")
    ]] std::vector<std::string>
        tag;

    [[
        = clap::short_arg('f'), = clap::long_arg, = clap::value_name("string"),
        = clap::description("Name of the Dockerfile (Docker defaults to PATH/Dockerfile for a directory)")
    ]] std::optional<std::string>
        file;

    [[ = clap::long_arg, = clap::value_name("list"),
       = clap::description("Set build-time variables") ]] std::vector<std::string>
        buildArg;

    // An English "no-" prefix does not infer a false action.
    [[ = clap::long_arg("no-cache"), = clap::description("Do not use cache when building the image") ]] bool noCache;

    [[ = clap::long_arg, = clap::description("Always attempt to pull a newer version of the image") ]] bool pull;

    [[
        = clap::short_arg('q'), = clap::long_arg,
        = clap::description("Suppress the build output and print image ID on success")
    ]] bool quiet;

    [[= clap::value_name("PATH | URL | -")]] std::string context; // stdin is not read by this example.
};

struct[[= clap::description("List containers")]] Ps {
    [[
        = clap::short_arg('a'), = clap::long_arg,
        = clap::description("Show all containers (default shows just running)")
    ]] bool all;

    [[ = clap::short_arg('q'), = clap::long_arg, = clap::description("Only display container IDs") ]] bool quiet;

    [[
        = clap::short_arg('f'), = clap::long_arg, = clap::value_name("filter"),
        = clap::description("Filter output based on conditions provided")
    ]] std::vector<std::string>
        filter;

    [[
        = clap::short_arg('n'), = clap::long_arg, = clap::value_name("int"),
        = clap::description("Show n last created containers (includes all states; default: -1)")
    ]] int last = -1;
};

struct[[ = clap::command_name("docker"), = clap::description("Parsing-only subset of Docker: run, build, ps.") ]]
    Docker {
    // Keep this subset command-local: Docker's inherited global options cannot
    // be represented by clap's disjoint parent/child option scopes.
    [[= clap::subcommand]] std::variant<Run, Build, Ps> command;
};

constexpr clap::settings options{
    .delimiter = clap::no_delim,
    // Docker reserves -h for run --hostname; help is long-only everywhere.
    .help_names = {clap::long_arg("help")},
};

constexpr clap::default_help help{
    .options =
        {
            .usage = clap::usage::minimal,
            .show_arguments = false,
            .show_properties = false,
        },
};

int main(int argc, char **argv) {
    if (example::first_arg_is(argc, argv, {"-v", "--version"})) {
        std::cout << "clap Docker CLI example (not Docker)\n";
        return 0;
    }
    return example_main<Docker, options, help>(argc, argv);
}
