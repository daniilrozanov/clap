#include <clap/clap.h>

#include "example_main.h"

#include <optional>
#include <string>

// 02_aliases --mode application/json --stdout --debug -v --quiet -vv
// 02_aliases -J --yaml --serial --half --tab --disable-color --no-cache
// 02_aliases --unlimited --log-stderr --fallback-json
// 02_aliases --json=false                  # Error: constants take no value.

enum class Format {
    Text[[= clap::enum_name("text")]],
    Json[[ = clap::enum_name, = clap::enum_name("json"), = clap::enum_name("application/json") ]],
    Yaml[[= clap::enum_name("yaml")]]
};

constexpr clap::settings options{.negative_names = true};

struct[[= clap::command_name("aliases")]] Aliases {
    // Different names can consume text or assign a typed constant to one field.
    [[
        = clap::short_arg('f'), = clap::long_arg, = clap::long_arg("mode"),
        = clap::short_arg('J', Format::Json), = clap::long_arg("json", Format::Json),
        = clap::long_arg("yaml", Format::Yaml)
    ]] Format format = Format::Text;

    [[
        = clap::short_arg('o'), = clap::long_arg, = clap::long_arg("out"),
        = clap::long_arg("stdout", "-")
    ]] std::string output = "result.txt";

    // Actions run in input order. Even this initializer is reset to zero.
    [[
        = clap::short_arg('v'), = clap::long_arg, = clap::count, = clap::long_arg("debug", 3u),
        = clap::short_arg('q', 0u), = clap::long_arg("quiet", 0u)
    ]] unsigned verbose = 99;

    [[ = clap::short_arg('j'), = clap::long_arg, = clap::long_arg("serial", 1u) ]] unsigned jobs =
        4;

    [[ = clap::long_arg, = clap::long_arg("half", 0.5) ]] double ratio = 1.0;

    [[ = clap::long_arg, = clap::long_arg("tab", '\t') ]] char delimiter = ',';

    // Override global generation: use explicit inverse aliases, not --no-color.
    [[
        = clap::short_arg('c'), = clap::long_arg, = clap::short_arg('C', false),
        = clap::long_arg("disable-color", false), = clap::negative_names(false)
    ]] bool color = true;

    [[= clap::long_arg]] std::optional<bool>
        cache; // Absent -> nullopt, --cache -> true, --no-cache -> false.

    [[ = clap::long_arg, = clap::long_arg("unlimited", 0) ]] std::optional<int> limit;

    [[ = clap::long_arg, = clap::long_arg("log-stderr", "stderr") ]] std::optional<std::string> log;

    [[ = clap::long_arg, = clap::long_arg("fallback-json", Format::Json) ]] std::optional<Format>
        fallback;
};

int main(int argc, char **argv) { return example_main<Aliases, options>(argc, argv); }
