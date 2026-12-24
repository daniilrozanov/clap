#include <clap/parse.h>

#include <cstdint>

enum class format : std::uint8_t {
    pdf
};

struct args {
    [[ = clap::enum_flags, = clap::short_arg('p', format::pdf), = clap::value_name("FORMAT") ]] format output;
};

auto probe() { return clap::parse<args>(0, nullptr); }
