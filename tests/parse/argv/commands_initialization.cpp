#include "../support.hpp"
#include <stdexcept>
#include <variant>
#include <vector>

namespace {
int child_calls = 0;
struct Child {
    [[= clap::long_arg]] int value = ++child_calls;
    [[ = clap::short_arg('v'), = clap::count ]] int count = 9;
    std::string image;
    [[= clap::remainder]] std::vector<std::string> tail = {"default"};
};
struct Root {
    [[= clap::subcommand]] std::variant<std::monostate, Child> command;
};
struct Throwing {
    [[= clap::long_arg]] int value = []() -> int {
        throw std::runtime_error("child initializer");
    }();
};
struct Exceptional {
    [[= clap::subcommand]] std::variant<std::monostate, Throwing> command;
};
} // namespace

TEST_CASE("newly selected child initializes once and resets active storage",
          "[parse][stage17][command]") {
    child_calls = 0;
    parse_test::inspect<Root>({"app", "child", "-v", "image"}, [](const auto &actual) {
        REQUIRE(std::holds_alternative<Child>(actual.command));
        const auto &child = std::get<Child>(actual.command);
        CHECK(child_calls == 1);
        CHECK(child.value == 1);
        CHECK(child.count == 1);
        CHECK(child.image == "image");
        CHECK(child.tail.empty());
    });
}

TEST_CASE("unselected monostate does not initialize a child", "[parse][stage17][command]") {
    child_calls = 0;
    parse_test::inspect<Root>({"app"}, [](const auto &actual) {
        CHECK(std::holds_alternative<std::monostate>(actual.command));
        CHECK(child_calls == 0);
    });
}

TEST_CASE("selected child initializer exceptions propagate", "[parse][stage17][command]") {
    parse_test::argv_input input{"app", "throwing", "--help"};
    CHECK_THROWS_AS(clap::parse<Exceptional>(input.argc(), input.argv()), std::runtime_error);
}
