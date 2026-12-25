#include <clap/parse_error.h>

struct Args {
    int value;
};

auto describe(const clap::parse_error<Args> &error) { return error.to_string(); }
