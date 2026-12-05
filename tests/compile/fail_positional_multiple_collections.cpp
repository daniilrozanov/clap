#include <clap/parse.h>
#include <vector>

struct Args {
    std::vector<int> first;
    std::vector<int> second;
};

auto probe() { return clap::parse<Args>(0, nullptr); }
