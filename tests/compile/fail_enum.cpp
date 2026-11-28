#include <clap/clap.h>

enum class Choice {
    First[[= clap::enum_name("same")]],
    Second[[= clap::enum_name("same")]]
};
struct Bad {
    Choice choice;
};

auto probe() { return clap::parse<Bad>(std::span<const std::string_view>{}); }
