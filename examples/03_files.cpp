#include <clap/clap.h>

#include "example_main.h"

#include <string>
#include <vector>

// 03_files out                             # Preserve {"README.md"}.
// 03_files out first.txt second.txt        # Replace defaults, then append.
// 03_files out first.txt --dry-run second.txt
// 03_files out -- --help -draft.txt        # Literal filenames after --.
// 03_files out ""                          # One empty string, not an empty list.

struct[[= clap::command_name("files")]] Files {
    std::string destination; // For a required destination after the collection, see 09_mv.cpp.

    [[ = clap::short_arg('n'), = clap::long_arg ]] bool dryRun;

    // Keep each filename whole, even when it contains a comma.
    [[= clap::no_delim]] std::vector<std::string> files = {"README.md"};
};

int main(int argc, char **argv) { return example_main<Files>(argc, argv); }
