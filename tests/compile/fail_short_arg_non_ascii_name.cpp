#include <clap/parse.h>

struct Args {
    [[= clap::short_arg('\x80')]] int value;
};

auto probe() { return clap::parse<Args>(0, nullptr); }
