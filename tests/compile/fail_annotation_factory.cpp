#include <clap/parse.h>

struct Bad {
    [[ = 42, = clap::description ]] int value;
};

auto probe() { return clap::parse<Bad>(0, nullptr); }
