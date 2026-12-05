#include <clap/clap.h>

struct Bad {
    int first = 1;
    int second;
};

auto probe() { return clap::parse<Bad>(0, nullptr); }
