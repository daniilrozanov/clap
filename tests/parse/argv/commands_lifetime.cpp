#include "../support.hpp"

namespace {
int first_calls = 0;
int second_calls = 0;
int counter_calls = 0;

struct First {
    [[= clap::long_arg]] int initial = ++first_calls;
    [[ = clap::short_arg('v'), = clap::count ]] unsigned counter = (++counter_calls, 7);
    std::string prefix;
    [[= clap::remainder]] std::vector<std::string> raw = {"discarded"};
};
struct Second {
    [[= clap::long_arg]] int initial = ++second_calls;
    [[ = clap::short_arg('v'), = clap::count ]] unsigned counter = (++counter_calls, 7);
    [[= clap::long_arg]] std::vector<int> defaults = {9};
};
struct Root {
    [[= clap::subcommand]] std::variant<First, Second> command;
};

template <typename Check>
void inspect_both(std::initializer_list<std::string_view> command, Check check) {
    first_calls = second_calls = counter_calls = 0;
    parse_test::inspect<Root>(command, check);
    first_calls = second_calls = counter_calls = 0;
    auto result = clap::parse<Root>(std::span(command.begin() + 1, command.size() - 1));
    REQUIRE(result);
    REQUIRE(std::holds_alternative<Root>(*result));
    check(std::get<Root>(*result));
}
} // namespace

TEST_CASE("selected first alternative reuses initialized storage", "[parse][stage17][command]") {
    inspect_both({"app", "first", "-v", "prefix", "--help"}, [](const Root &actual) {
        REQUIRE(std::holds_alternative<First>(actual.command));
        const auto &child = std::get<First>(actual.command);
        CHECK(first_calls == 1);
        CHECK(second_calls == 0);
        CHECK(counter_calls == 1);
        CHECK(child.initial == 1);
        CHECK(child.counter == 1);
        CHECK(child.prefix == "prefix");
        CHECK(child.raw == std::vector<std::string>{"--help"});
    });
}

TEST_CASE("selecting a different alternative initializes and resets it once",
          "[parse][stage17][command]") {
    inspect_both({"app", "second", "-vv"}, [](const Root &actual) {
        REQUIRE(std::holds_alternative<Second>(actual.command));
        const auto &child = std::get<Second>(actual.command);
        CHECK(first_calls == 1);
        CHECK(second_calls == 1);
        CHECK(counter_calls == 2);
        CHECK(child.initial == 1);
        CHECK(child.counter == 2);
        CHECK(child.defaults == std::vector<int>{9});
    });
}
