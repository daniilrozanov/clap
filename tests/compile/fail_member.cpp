#include <clap/clap.h>

struct Bad {
    const int value = 1;
};

auto probe() { return clap::parse<Bad>(0, nullptr); }
