#include <clap/parse.h>

struct Args {
    [[= clap::short_arg('1')]] int value;
};

auto probe() { return clap::parse<Args>(0, nullptr); }

static_assert(noexcept(clap::parse<Args>(0, nullptr)));
