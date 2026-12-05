#include <clap/parse.h>

struct Args {
    [[= clap::short_arg]] int _value;
};

auto probe() { return clap::parse<Args>(0, nullptr); }
