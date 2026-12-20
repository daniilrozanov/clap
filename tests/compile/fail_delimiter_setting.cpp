#include <clap/parse.h>

struct Empty {};

static_assert(noexcept(clap::parse<Empty, clap::settings{.delimiter = "::"}>(0, nullptr)));
