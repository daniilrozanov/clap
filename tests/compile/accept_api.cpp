#include <clap/clap.h>

enum class Format {
    Text,
    Json[[ = clap::enum_name("json"), = clap::description("JSON output.") ]]
};

// clang-format off
struct [[=clap::command_name, =clap::command_name("r")]] Run {
    [[=clap::short_arg('f'), =clap::long_arg, =clap::long_arg("json", Format::Json),
      =clap::value_name("FORMAT")]] Format format = Format::Text;
    [[=clap::long_arg("file", "default.txt")]] std::optional<std::string> file;
    [[=clap::long_arg, =clap::negative_names(false)]] std::optional<bool> color;
    std::string image;
    [[=clap::remainder]] std::vector<std::string> tail;
};
struct [[=clap::command_name("app"), =clap::description("Example.")]] Args {
    [[=clap::short_arg('v'), =clap::count, =clap::long_arg("quiet", 0)]] int verbosity;
    [[=clap::subcommand, =clap::value_name("COMMAND")]] std::variant<std::monostate, Run> command;
};
// clang-format on

constexpr clap::settings options{
    .on_repeat = clap::repeat_policy::error,
    .negative_names = true,
    .help_names = {clap::short_arg('H'), clap::long_arg("usage")},
    .version = "app 1.2.3",
};

int main(int argc, char **argv) {
    auto result = clap::parse<Args, options>(argc, argv);
    return result ? 0 : 1;
}
