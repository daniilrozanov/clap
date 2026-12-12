#include <clap/annotations.h>
#include <clap/parse.h>

#include <vector>

struct args {
    [[= clap::remainder]] std::vector<int> rest;
    int tail;
};

auto probe() { return clap::parse<args>(0, nullptr); }
