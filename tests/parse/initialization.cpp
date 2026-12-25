#include "support.hpp"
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

TEST_CASE("initializers run before an empty invocation returns", "[parse][initialization]") {
    calls = 0;
    parse_test::argv_input input{"app"};
    auto result = clap::parse<Initialized>(input.argc(), input.argv());
    REQUIRE(result);
    REQUIRE(std::holds_alternative<Initialized>(*result));
    CHECK(calls == 1);
    CHECK(std::get<Initialized>(*result).value == 1);
}

TEST_CASE("initializer exceptions propagate", "[parse][initialization]") {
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

TEST_CASE("initialization resets counters and raw storage", "[parse][initialization]") {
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

TEST_CASE("flatten preserves ordinary initialization and leaf requiredness", "[parse][initialization][flatten]") {
    struct leaves {
        [[= clap::long_arg]] int required;
        [[= clap::long_arg]] int defaulted = next();
        [[= clap::long_arg]] bool flag;
    };
    struct args {
        [[= clap::flatten]] leaves nested = {42, next(), true};
    };
    calls = 0;
    parse_test::error<args>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt, "--required");
    CHECK(calls == 1);
    calls = 0;
    parse_test::inspect<args>({"app", "--required=8"}, [](const auto &actual) {
        CHECK(calls == 1);
        CHECK(actual.nested.required == 8);
        CHECK(actual.nested.defaulted == 1);
        CHECK(actual.nested.flag);
    });
    struct ordinary {
        [[= clap::flatten]] Initialized nested;
    };
    calls = 0;
    constexpr auto &schema = clap::detail::command_schema<ordinary, {}>;
    const auto text = clap::default_help{}(schema, "ordinary");
    CHECK_FALSE(text.empty());
    CHECK(calls == 0);
    parse_test::inspect<ordinary>({"app"}, [](const auto &actual) {
        CHECK(calls == 1);
        CHECK(actual.nested.value == 1);
    });
    struct exceptional {
        [[= clap::flatten]] Throwing nested;
    };
    parse_test::argv_input input{"app", "--help"};
    CHECK_THROWS_AS(clap::parse<exceptional>(input.argc(), input.argv()), std::runtime_error);
}

TEST_CASE("flatten resets raw fragments after an enclosing prefix", "[parse][initialization][flatten]") {
    struct fragment {
        [[ = clap::long_arg, = clap::count ]] unsigned count = 9;
        [[= clap::remainder]] std::vector<std::string_view> tail = {"default"};
    };
    struct args {
        int prefix;
        [[= clap::flatten]] fragment nested;
    };
    parse_test::inspect<args>({"app", "--count", "1"}, [](const auto &actual) {
        CHECK(actual.nested.count == 1);
        CHECK(actual.nested.tail.empty());
    });
    parse_test::inspect<args>({"app", "1", "--help", "a,b", "--"}, [](const auto &actual) {
        CHECK(actual.nested.count == 0);
        CHECK(actual.nested.tail == std::vector<std::string_view>{"--help", "a,b", "--"});
    });
}
