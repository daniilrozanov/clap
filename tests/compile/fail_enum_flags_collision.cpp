#include <clap/parse.h>

#include <cstdint>
#include <variant>

enum class format : std::uint8_t {
    pdf
};

struct child {
    [[ = clap::enum_flags, = clap::long_arg("pdf", format::pdf) ]] format output;
};

struct args {
    [[= clap::subcommand]] std::variant<std::monostate, child> command;
};

static_assert(noexcept(clap::parse<args>(0, nullptr)));
