#include <clap/annotations.h>
#include <clap/parse.h>

#include <vector>

struct args {
    int prefix;
    std::vector<int> values;
    [[= clap::long_arg]] bool verbose;
    int tail;
    std::vector<int> more;
};

auto probe() { return clap::parse<args>(0, nullptr); }
