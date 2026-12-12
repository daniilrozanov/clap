#include <clap/parse.h>

#include <optional>
#include <vector>

struct args {
    std::optional<int> prefix;
    std::vector<int> values;
    int tail;
};

auto probe() { return clap::parse<args>(0, nullptr); }
