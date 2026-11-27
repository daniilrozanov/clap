#include <catch2/catch_test_macros.hpp>

#include <clap/clap.h>

#include <vector>

#include "test_checks.hpp"

struct OkEmpty {};

struct OkNoPositional {
    [[=clap::long_arg]] int a;
};

struct OkNoMultiArg {
    int a;
};

struct OkOnlyMultiArg {
    std::vector<int> a;
};

struct OkLastMultiArg {
    int a;
    int b;
    std::vector<int> c;
};

struct ErrNotLastMultiArg {
    std::vector<int> a;
    int b;
};

struct ErrMoreThan1MultiArg {
    std::vector<int> a;
    std::vector<int> b;
};

TEST_CASE("positional validation", "[validation][positional]") {
    CHECK(valid_positional(^^OkEmpty));
    CHECK(valid_positional(^^OkNoPositional));
    CHECK(valid_positional(^^OkNoMultiArg));
    CHECK(valid_positional(^^OkOnlyMultiArg));
    CHECK(valid_positional(^^OkLastMultiArg));
    CHECK_FALSE(valid_positional(^^ErrNotLastMultiArg));
    CHECK_FALSE(valid_positional(^^ErrMoreThan1MultiArg));
}
