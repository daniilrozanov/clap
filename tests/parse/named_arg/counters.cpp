#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <limits>
namespace {
struct Args {
    [[
        = clap::short_arg('v'), = clap::long_arg("verbose"), = clap::long_arg("reset", 0), = clap::short_arg('D', 3),
        = clap::count
    ]] unsigned count = 9;
    bool operator==(const Args &) const = default;
};
template <typename T>
struct CounterLimits {
    [[
        = clap::count, = clap::short_arg('v'), = clap::long_arg("near", std::numeric_limits<T>::max() - 1),
        = clap::long_arg("max", std::numeric_limits<T>::max()), = clap::long_arg("reset", 0)
    ]] T value;
    bool operator==(const CounterLimits &) const = default;
};
} // namespace
TEST_CASE("counter aliases execute increment and reset in order", "[parse][counter]") {
    parse_test::success(Args{0}, {"app"});
    parse_test::success(Args{3}, {"app", "-vv", "--verbose"});
    parse_test::success(Args{1}, {"app", "-vv", "--reset", "-v"});
    parse_test::success(Args{4}, {"app", "-vDv"});
}

TEMPLATE_TEST_CASE("counter overflow is checked before each increment", "[parse][counter]", short, unsigned short, int,
                   unsigned, long, unsigned long, long long, unsigned long long) {
    using T = TestType;
    using Counter = CounterLimits<T>;
    SECTION("maximum can be reached") {
        parse_test::success(Counter{std::numeric_limits<T>::max()}, {"app", "--near", "-v"});
    }
    SECTION("maximum cannot be incremented") {
        parse_test::error<Counter>({"app", "--max", "-v"}, clap::parse_errc::invalid_value, 2, "-v");
    }
    SECTION("later reset cannot repair overflow") {
        parse_test::error<Counter>({"app", "--max", "-v", "--reset"}, clap::parse_errc::invalid_value, 2, "-v");
    }
    SECTION("overflow inside a group") {
        const char *tokens[]{"app", "--near", "-vvv"};
        const auto result = clap::parse<Counter>(3, tokens);
        REQUIRE_FALSE(result);
        const auto &error = result.error();
        CHECK(error.code() == clap::parse_errc::invalid_value);
        REQUIRE(error.location());
        CHECK(error.location()->argument_index == 2);
        CHECK(error.location()->token == "-vvv");
        CHECK(error.location()->offset == 2);
        CHECK(error.location()->fragment() == "v");
        CHECK_FALSE(error.cause());
        const auto text = error.to_string();
        CHECK(text.contains("'-v'"));
        CHECK(text.contains("'-vvv'"));
    }
}

TEST_CASE("signed counter constants may be negative", "[parse][counter]") {
    struct SignedCounter {
        [[ = clap::count, = clap::short_arg('v'), = clap::long_arg("negative", -2) ]] int value;
        bool operator==(const SignedCounter &) const = default;
    };
    parse_test::success(SignedCounter{-1}, {"app", "--negative", "-v"});
}

TEST_CASE("counter initializer executes before reset and increment", "[parse][counter]") {
    static int calls = 0;
    calls = 0;
    struct InitializedCounter {
        [[ = clap::count, = clap::short_arg('v') ]] int value = (++calls, 9);
    };
    parse_test::inspect<InitializedCounter>({"app", "-v"}, [](const auto &actual) {
        CHECK(calls == 1);
        CHECK(actual.value == 1);
    });
}

TEST_CASE("counter groups continue through flags until a value-taking name", "[parse][counter]") {
    struct Group {
        [[ = clap::short_arg('v'), = clap::count ]] unsigned count = 0;
        [[= clap::short_arg('q')]] bool quiet = false;
        [[= clap::short_arg('o')]] std::string output = "";
        bool operator==(const Group &) const = default;
    };
    SECTION("separate") { parse_test::success(Group{1, true, "file"}, {"app", "-vqo", "file"}); }
    SECTION("attached") { parse_test::success(Group{1, true, "file"}, {"app", "-vqofile"}); }
    SECTION("value-looking actions") { parse_test::success(Group{0, false, "-vq"}, {"app", "-o-vq"}); }
    SECTION("separator-looking value") { parse_test::success(Group{1, false, "--"}, {"app", "-vo", "--"}); }
}
