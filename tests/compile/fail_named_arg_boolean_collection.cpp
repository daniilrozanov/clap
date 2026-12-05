#include <clap/parse.h>
#include <vector>

struct Args {
    [[= clap::long_arg]] std::vector<bool> values;
};

auto probe() { return clap::parse<Args>(0, nullptr); }
