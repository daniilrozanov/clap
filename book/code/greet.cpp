#include <clap/clap.h>

#include <cstdio>
#include <optional>
#include <print>
#include <string>
#include <variant>

enum class file_format {
    pdf,
    docx,
    djvu
};

struct [[=clap::command_name("greet")]] arguments {
    std::string name;

    [[=clap::short_arg('n'), =clap::long_arg]]
    int times = 1;

    [[=clap::short_arg, =clap::long_arg, =clap::long_arg("wow")]]
    bool excited;

    [[=clap::short_arg('o'), =clap::long_arg]]
    std::optional<std::string> output;

    [[=clap::short_arg, =clap::long_arg, =clap::enum_flags]]
    file_format format = file_format::pdf;

    [[=clap::short_arg('v'), =clap::long_arg("info", 3), =clap::count]]
    int verbosity;
};

int main(int argc, char **argv) {
    const auto result = clap::parse<arguments>(argc, argv);
    if (!result) {
        std::print(stderr, "{}\n", result.error());
        return 2;
    }
    if (const auto *help = std::get_if<clap::help_request>(&*result)) {
        std::print("{}", help->text);
        return 0;
    }

    const arguments& args = std::get<arguments>(*result);
    (void)args; // Pass the parsed arguments to your application here.
}
