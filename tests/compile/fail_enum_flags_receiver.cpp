#include <clap/parse.h>

struct args {
    [[ = clap::long_arg, = clap::enum_flags ]] int output;
};

auto probe() { return clap::parse<args>(0, nullptr); }
