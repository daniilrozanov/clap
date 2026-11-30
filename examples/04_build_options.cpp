#include <clap/clap.h>

#include "example_main.h"

#include <string>
#include <vector>

// 04_build_options main.cpp
// 04_build_options main.cpp -Iinclude --include vendor -DDEBUG=1 --define TRACE
// 04_build_options main.cpp -W all --warning extra -j2 --jobs 8
// 04_build_options main.cpp -o first.o --output second.o  # Repetition error.
// 04_build_options main.cpp --include a b                # b is not another include.

enum class Warning {
    All[[= clap::enum_name("all")]],
    Extra[[= clap::enum_name("extra")]],
    Pedantic[[= clap::enum_name("pedantic")]]
};

constexpr clap::settings options{.on_repeat = clap::repeat_policy::error};

struct[[= clap::command_name("build-options")]] BuildOptions {
    std::string source;

    // Every occurrence consumes exactly one element, including through aliases.
    [[ = clap::short_arg('I'), = clap::long_arg ]] std::vector<std::string> include = {"system"};

    [[ = clap::short_arg('D'), = clap::long_arg ]] std::vector<std::string> define;

    [[ = clap::short_arg('W'), = clap::long_arg ]] std::vector<Warning> warning;

    [[= clap::long_arg]] std::vector<int> priority; // --priority -2 --priority 5

    // Field overrides beat global policy; accumulation above is not repetition.
    [[
        = clap::short_arg('j'), = clap::long_arg, = clap::on_repeat(clap::repeat_policy::last_wins)
    ]] unsigned jobs = 4;

    [[ = clap::short_arg('o'), = clap::long_arg ]] std::string output = "a.out";
};

int main(int argc, char **argv) { return example_main<BuildOptions, options>(argc, argv); }
