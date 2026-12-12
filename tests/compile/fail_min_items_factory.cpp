#include <clap/parse.h>

#include <vector>

struct Invalid {
    [[= clap::min_items]] std::vector<int> values;
};

static_assert(!noexcept(clap::parse<Invalid>(0, nullptr)));
