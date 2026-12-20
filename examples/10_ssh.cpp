#include <clap/clap.h>

#include "example_main.h"

#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

struct[[= clap::command_name("ssh")]] Args {
    [[= clap::short_arg('4')]] bool ipv4;
    [[= clap::short_arg('6')]] bool ipv6;
    [[= clap::short_arg('A')]] bool forward_agent;
    [[= clap::short_arg('C')]] bool compress;
    [[= clap::short_arg('N')]] bool no_command;
    [[= clap::short_arg('n')]] bool redirect_stdin;
    [[= clap::short_arg('q')]] bool quiet;
    [[= clap::short_arg('T')]] bool no_tty;
    [[ = clap::short_arg('t'), = clap::count ]] unsigned force_tty;
    [[ = clap::short_arg('v'), = clap::count ]] unsigned verbose;
    [[= clap::short_arg('X')]] bool x11;
    [[= clap::short_arg('Y')]] bool trusted_x11;

    [[ = clap::short_arg('b'), = clap::value_name("bind_address") ]] std::optional<std::string> bind_address;
    [[ = clap::short_arg('c'), = clap::value_name("cipher_spec") ]] std::optional<std::string> ciphers;
    [[ = clap::short_arg('F'), = clap::value_name("configfile") ]] std::optional<std::string> config_file;
    [[ = clap::short_arg('i'), = clap::value_name("identity_file") ]] std::vector<std::string> identities;
    [[ = clap::short_arg('J'), = clap::value_name("destination"),
       = clap::on_repeat(clap::repeat_policy::error) ]] std::optional<std::string>
        jump_host;
    [[ = clap::short_arg('L'), = clap::value_name("address") ]] std::vector<std::string> local_forwards;
    [[ = clap::short_arg('l'), = clap::value_name("login_name") ]] std::optional<std::string> login_name;
    [[ = clap::short_arg('o'), = clap::value_name("option") ]] std::vector<std::string> options;
    [[ = clap::short_arg('p'), = clap::value_name("port") ]] std::optional<std::uint16_t> port;
    [[ = clap::short_arg('R'), = clap::value_name("address") ]] std::vector<std::string> remote_forwards;

    [[= clap::value_name("destination")]] std::string destination;
    [[ = clap::remainder, = clap::value_name("command") ]] std::vector<std::string> command;
};

constexpr clap::settings settings{
    .delimiter = clap::no_delim,
    .help_names = {clap::long_arg("help")},
};

constexpr clap::default_help help{
    .options =
        {
            .usage = clap::usage::compact,
            .options = {.show = false},
            .show_arguments = false,
        },
};

int main(int argc, char **argv) {
    if (example::first_arg_is(argc, argv, {"-V"})) {
        std::cout << "clap SSH CLI example (not OpenSSH)\n";
        return 0;
    }
    return example_main<Args, settings, help>(argc, argv);
}
