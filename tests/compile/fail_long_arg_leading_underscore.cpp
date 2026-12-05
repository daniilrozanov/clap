#include <clap/parse.h>

struct Args {
    [[= clap::long_arg("_name")]] int value;
};

auto probe() { return clap::parse<Args>(0, nullptr); }
