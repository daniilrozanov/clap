#include <clap/annotations.h>
#include <clap/parse.h>

#include <vector>

struct args {
    std::vector<int> values;
    int tail;
    [[= clap::remainder]] std::vector<int> rest;
};

auto probe() { return clap::parse<args>(0, nullptr); }
