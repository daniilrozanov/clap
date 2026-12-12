#include <clap/parse.h>

#include <vector>

struct args {
    std::vector<int> values;
    int tail = 1;
};

auto probe() { return clap::parse<args>(0, nullptr); }
