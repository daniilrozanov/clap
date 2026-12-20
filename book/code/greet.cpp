#include <clap/clap.h>

#include <iostream>
#include <ranges>
#include <string>
#include <variant>

struct[[ = clap::command_name("greet"), = clap::description("Print a greeting.") ]] arguments {
    [[= clap::description("Who to greet.")]] std::string name;

    [[ = clap::short_arg('n'), = clap::long_arg, = clap::description("Number of greetings.") ]] unsigned times = 1;

    [[ = clap::short_arg, = clap::long_arg, = clap::description("Use an exclamation mark.") ]] bool excited;
};

int main(int argc, char **argv) {
    const auto result = clap::parse<arguments>(argc, argv);
    if (!result) {
        std::cerr << result.error().to_string() << '\n';
        return 2;
    }
    if (const auto *help = std::get_if<clap::help_request>(&*result)) {
        std::cout << help->text;
        return 0;
    }
    const auto &args = std::get<arguments>(*result);
    for (const auto _ : std::views::indices(args.times))
        std::cout << "Hello, " << args.name << (args.excited ? "!\n" : ".\n");
}
