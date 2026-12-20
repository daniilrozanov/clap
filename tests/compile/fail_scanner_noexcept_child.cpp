#include <clap/parse.h>

#include <expected>
#include <string_view>
#include <variant>

struct value {};

template <>
struct clap::scanner<value> {
    static std::expected<value, clap::scan_error> scan(std::string_view &) noexcept;
};

int initialize();

struct good {};
struct bad {
    value input;
};
struct root {
    [[= clap::long_arg]] int number = initialize();
    [[= clap::subcommand]] std::variant<good, bad> command;
};

static_assert(!noexcept(clap::parse<root>(0, nullptr)));
