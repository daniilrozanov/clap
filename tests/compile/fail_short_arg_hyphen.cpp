#include <clap/parse.h>

struct args {
    [[= clap::short_arg('-')]] bool flag;
};

auto probe() { return clap::parse<args>(0, nullptr); }
