#include <clap/clap.h>

struct Bad {
    unsigned value : 1;
};

auto probe() { return clap::parse<Bad>(0, nullptr); }
