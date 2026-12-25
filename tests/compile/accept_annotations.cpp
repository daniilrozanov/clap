#include <clap/annotations.h>

#include <string_view>
#include <vector>

struct options {
    [[
        = clap::long_arg("output", "a\0b"), = clap::description("Output file."),
        = clap::on_repeat(clap::repeat_policy::error)
    ]] std::string_view output;
    [[ = clap::short_arg('v'), = clap::long_arg, = clap::negative_names(true) ]] bool verbose;
    [[ = clap::long_arg, = clap::delimiter(clap::no_delim) ]] std::vector<std::string_view> tags;
};

struct args {
    [[ = clap::flatten, = clap::help_heading("Options:") ]] options nested;
    [[ = clap::delimiter(":"), = clap::min_items(2u) ]] std::vector<int> values;
};
