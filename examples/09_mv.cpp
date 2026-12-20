#include <clap/clap.h>

#include "example_main.h"

#include <iostream>
#include <optional>
#include <string>
#include <vector>

struct[[ = clap::command_name("mv"), = clap::description("Rename SOURCE to DEST, or move SOURCE(s) to DEST.") ]] Args {
    [[
        = clap::short_arg('f', "force"), = clap::long_arg("force", "force"), = clap::short_arg('i', "interactive"),
        = clap::long_arg("interactive", "interactive"), = clap::short_arg('n', "no-clobber"),
        = clap::long_arg("no-clobber", "no-clobber"),
        = clap::description("overwrite without prompting (-f), prompt (-i), or skip (-n); last option wins")
    ]] std::optional<std::string>
        overwrite;

    [[
        = clap::long_arg("strip-trailing-slashes"),
        = clap::description("remove any trailing slashes from each SOURCE argument")
    ]] bool strip_trailing_slashes;

    [[
        = clap::short_arg('S'), = clap::long_arg("suffix"), = clap::value_name("SUFFIX"),
        = clap::description("override the usual backup suffix")
    ]] std::optional<std::string>
        suffix;

    [[
        = clap::short_arg('T'), = clap::long_arg("no-target-directory"),
        = clap::description("treat DEST as a normal file")
    ]] bool no_target_directory;

    [[ = clap::short_arg('v'), = clap::long_arg("verbose"),
       = clap::description("explain what is being done") ]] bool verbose;

    [[ = clap::min_items(1), = clap::value_name("SOURCE") ]] std::vector<std::string> sources;

    [[= clap::value_name("DEST")]] std::string destination;
};

constexpr clap::settings settings{
    .delimiter = clap::no_delim,
    .help_names = {clap::long_arg("help")},
};

constexpr clap::default_help help{
    .options =
        {
            .usage = {.mode = clap::usage::mode::summary, .placeholder = {"[OPTION]..."}},
            .options = {.title = std::nullopt, .long_value_separator = clap::options::value_separator::equals},
            .show_arguments = false,
            .show_properties = false,
        },
};

int main(int argc, char **argv) {
    if (example::first_arg_is(argc, argv, {"--version"})) {
        std::cout << "clap mv CLI example (not GNU mv)\n";
        return 0;
    }
    return example_main<Args, settings, help>(argc, argv);
}
