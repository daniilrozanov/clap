#include <clap/parse.h>

#include <cstdint>

enum class format : std::uint8_t {
    json[[ = clap::enum_name("application/json"), = clap::enum_name ]]
};

struct args {
    [[ = clap::long_arg, = clap::enum_flags ]] format output;
};

auto probe() { return clap::parse<args>(0, nullptr); }
