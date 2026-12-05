#include <clap/parse.h>

struct Args {
    [[= clap::long_arg(".name")]] int value;
};

auto probe() { return clap::parse<Args>(0, nullptr); }
