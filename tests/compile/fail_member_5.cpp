#include <clap/clap.h>

struct Bad {
    int value[2];
};

auto probe() { return clap::parse<Bad>(0, nullptr); }
