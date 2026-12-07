#include <clap/parse.h>

struct Invalid {
    [[= clap::delimiter(clap::no_delim)]] int value;
};

static_assert(noexcept(clap::parse<Invalid>(0, nullptr)));
