#include <clap/parse.h>

#include <optional>
#include <string>
#include <string_view>

struct args {
    [[= clap::short_arg('s', std::string_view{"-"})]] std::optional<std::string> output;
};

static_assert(!noexcept(clap::parse<args>(0, nullptr)));
