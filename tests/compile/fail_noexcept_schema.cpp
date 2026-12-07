#include <clap/parse.h>

int initialize();

struct Bad {
    [[= clap::long_arg("same")]] int first = initialize();
    [[= clap::long_arg("same")]] int second;
};

static_assert(!noexcept(clap::parse<Bad>(0, nullptr)));
