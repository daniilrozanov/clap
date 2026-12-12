#include <clap/parse.h>

#include <vector>

struct args {
    int prefix = 1;
    std::vector<int> values;
    int tail;
};

auto probe() { return clap::parse<args>(0, nullptr); }
