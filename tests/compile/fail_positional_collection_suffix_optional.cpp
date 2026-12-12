#include <clap/parse.h>

#include <optional>
#include <vector>

struct args {
    std::vector<int> values;
    int required;
    std::optional<int> tail;
};

auto probe() { return clap::parse<args>(0, nullptr); }
