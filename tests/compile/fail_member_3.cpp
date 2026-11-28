#include <clap/clap.h>

struct Bad {
    volatile int value;
};

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
