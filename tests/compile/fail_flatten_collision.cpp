#include <clap/parse.h>

struct bundle {
    [[= clap::long_arg]] bool color;
};
struct args {
    [[= clap::flatten]] bundle nested;
    [[= clap::long_arg("no-color")]] bool other;
};

auto result = clap::parse<args, clap::settings{.negative_names = true}>(0, nullptr);
