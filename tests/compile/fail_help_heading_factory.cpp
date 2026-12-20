#include <clap/parse.h>

struct args {
    [[= clap::help_heading]] int value;
};

auto result = clap::parse<args>(0, nullptr);
