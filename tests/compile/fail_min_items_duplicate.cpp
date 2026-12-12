#include <clap/parse.h>

#include <vector>

struct Invalid {
    [[ = clap::min_items(1), = clap::min_items(2) ]] std::vector<int> values;
};

static_assert(!noexcept(clap::parse<Invalid>(0, nullptr)));
