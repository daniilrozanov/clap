#include <clap/clap.h>

struct Bad {
    volatile int value;
};

auto probe() { return clap::parse<Bad>(0, nullptr); }
