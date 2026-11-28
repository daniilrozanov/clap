#include <clap/clap.h>

struct Bad {
    const int value = 1;
};

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
