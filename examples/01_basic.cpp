#include <clap/clap.h>

#include "example_main.h"

#include <optional>
#include <string>

// No file is opened: these examples only print the resulting argument values.
// 01_basic input.txt
// 01_basic input.txt -j 8 --offset=-3 -r1.5 -d : --format json -nvvo report.txt
// 01_basic input.txt --jobs invalid
// 01_basic --help

enum class Format {
    Text,
    Json,
    Yaml
};

struct[[= clap::command_name("basic")]] Basic {
    std::string input; // No name annotation means a required positional.

    // Both names are inferred: -j and --jobs.
    [[ = clap::short_arg, = clap::long_arg ]] unsigned jobs = 4;

    [[ = clap::short_arg('s'), = clap::long_arg ]] int offset = 0;

    [[ = clap::short_arg('r'), = clap::long_arg ]] double ratio = 1.0;

    [[ = clap::short_arg('d'), = clap::long_arg ]] char delimiter = ',';

    [[ = clap::short_arg('f'), = clap::long_arg ]] Format format =
        Format::Text; // Inferred enumerator names: text, json, yaml.

    [[ = clap::short_arg('n'),
       = clap::long_arg ]] bool dryRun; // --dry-run assigns true; absence produces false.

    [[ = clap::short_arg('v'), = clap::long_arg,
       = clap::count ]] unsigned verbose; // -vvv produces 3.

    [[ = clap::short_arg('o'), = clap::long_arg ]] std::optional<std::string>
        output; // Absence produces nullopt.

    [[ = clap::short_arg('l'), = clap::long_arg ]] std::optional<int> limit =
        10; // Absence preserves an explicit initializer.
};

int main(int argc, char **argv) { return example_main<Basic>(argc, argv); }
