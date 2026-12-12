#include <clap/parse.h>

#include <vector>

struct Invalid {
    [[ = clap::long_arg, = clap::min_items(0) ]] std::vector<int> values;
};

static_assert(!noexcept(clap::parse<Invalid>(0, nullptr)));
