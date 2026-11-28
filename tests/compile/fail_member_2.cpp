#include <clap/clap.h>

int initial_value = 0;
struct Bad {
    int &value = initial_value;
};

auto probe() { return clap::parse<Bad>(0, nullptr); }
