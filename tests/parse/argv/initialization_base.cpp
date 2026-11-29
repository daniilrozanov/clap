#include "../support.hpp"
#include <stdexcept>
#include <vector>

namespace {
int calls = 0;
int next() { return ++calls; }
struct Initialized {
    [[= clap::long_arg]] int value = next();
};
struct Throwing {
    [[= clap::long_arg]] int value = []() -> int { throw std::runtime_error("initializer"); }();
};
struct Counter {
    [[ = clap::long_arg, = clap::count ]] unsigned count = 9;
};
struct Raw {
    [[= clap::remainder]] std::vector<std::string> tail = {"default"};
};
} // namespace

TEST_CASE("initializers run before an empty invocation returns",
          "[parse][stage01][initialization]") {
    calls = 0;
    parse_test::argv_input input{"app"};
    auto result = clap::parse<Initialized>(input.argc(), input.argv());
    REQUIRE(result);
    REQUIRE(std::holds_alternative<Initialized>(*result));
    CHECK(calls == 1);
    CHECK(std::get<Initialized>(*result).value == 1);
}

TEST_CASE("initializer exceptions propagate", "[parse][stage01][initialization]") {
    SECTION("empty invocation") {
        parse_test::argv_input input{"app"};
        CHECK_THROWS_AS(clap::parse<Throwing>(input.argc(), input.argv()), std::runtime_error);
    }
    SECTION("before terminal request") {
        parse_test::argv_input input{"app", "--help"};
        CHECK_THROWS_AS(clap::parse<Throwing>(input.argc(), input.argv()), std::runtime_error);
    }
    SECTION("before invalid input") {
        parse_test::argv_input input{"app", "--unknown"};
        CHECK_THROWS_AS(clap::parse<Throwing>(input.argc(), input.argv()), std::runtime_error);
    }
}

TEST_CASE("initialization resets counters and raw storage", "[parse][stage01][initialization]") {
    SECTION("counter") {
        parse_test::argv_input input{"app"};
        auto result = clap::parse<Counter>(input.argc(), input.argv());
        REQUIRE(result);
        REQUIRE(std::holds_alternative<Counter>(*result));
        CHECK(std::get<Counter>(*result).count == 0);
    }
    SECTION("raw storage") {
        parse_test::argv_input input{"app"};
        auto result = clap::parse<Raw>(input.argc(), input.argv());
        REQUIRE(result);
        REQUIRE(std::holds_alternative<Raw>(*result));
        CHECK(std::get<Raw>(*result).tail.empty());
    }
}
