#include <clap/clap.h>

struct Bad {
    int first = 1;
    int second;
};

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
