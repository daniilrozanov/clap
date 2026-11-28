#include <clap/clap.h>

struct Bad {
    int value[2];
};

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
