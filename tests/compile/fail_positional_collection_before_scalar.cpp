#include <clap/parse.h>
#include <vector>

struct Args {
    std::vector<int> values;
    int tail;
};

auto probe() { return clap::parse<Args>(0, nullptr); }
