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
    [[= clap::long_arg]] int value = []() -> int { throw std::runtime_error("child initializer"); }();
};
struct Exceptional {
    [[= clap::subcommand]] std::variant<std::monostate, Throwing> command;
};
} // namespace

TEST_CASE("newly selected child initializes once and resets active storage", "[parse][command]") {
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

TEST_CASE("unselected monostate does not initialize a child", "[parse][command]") {
    child_calls = 0;
    parse_test::inspect<Root>({"app"}, [](const auto &actual) {
        CHECK(std::holds_alternative<std::monostate>(actual.command));
        CHECK(child_calls == 0);
    });
}

TEST_CASE("initializing a flattened optional selector does not select the child", "[parse][command][flatten]") {
    struct args {
        [[= clap::flatten]] Root nested{Child{.image = "seed"}};
    };
    child_calls = 0;
    SECTION("omission retains the initialized child after resets") {
        parse_test::inspect<args>({"app"}, [](const auto &actual) {
            REQUIRE(std::holds_alternative<Child>(actual.nested.command));
            const auto &child = std::get<Child>(actual.nested.command);
            CHECK(child.image == "seed");
            CHECK(child.count == 0);
            CHECK(child.tail.empty());
        });
    }
    SECTION("selection requires input even for the initialized image") {
        parse_test::error<args>({"app", "child"}, clap::parse_errc::missing_required_argument, std::nullopt, "image");
    }
    SECTION("selection reuses the child and assigns the supplied image") {
        parse_test::inspect<args>({"app", "child", "input"}, [](const auto &actual) {
            REQUIRE(std::holds_alternative<Child>(actual.nested.command));
            CHECK(std::get<Child>(actual.nested.command).image == "input");
        });
    }
    CHECK(child_calls == 1);
}

TEST_CASE("selected child initializer exceptions propagate", "[parse][command]") {
    parse_test::argv_input input{"app", "throwing", "--help"};
    CHECK_THROWS_AS(clap::parse<Exceptional>(input.argc(), input.argv()), std::runtime_error);
}

TEST_CASE("flattened selectors reuse initialized alternatives and reset expanded children",
          "[parse][command][flatten]") {
    struct first {
        [[= clap::flatten]] Child nested;
    };
    struct second {
        [[= clap::flatten]] Child nested;
    };
    struct selection {
        [[= clap::subcommand]] std::variant<first, second> command;
    };
    struct args {
        [[= clap::flatten]] selection nested = {std::variant<first, second>{std::in_place_type<second>}};
    };
    child_calls = 0;
    parse_test::error<args>({"app"}, clap::parse_errc::missing_command, std::nullopt, "command");
    CHECK(child_calls == 1);
    child_calls = 0;
    parse_test::inspect<args>({"app", "second", "image"}, [](const auto &actual) {
        REQUIRE(std::holds_alternative<second>(actual.nested.command));
        const auto &child = std::get<second>(actual.nested.command).nested;
        CHECK(child_calls == 1);
        CHECK(child.value == 1);
        CHECK(child.count == 0);
        CHECK(child.tail.empty());
    });
    child_calls = 0;
    parse_test::inspect<args>({"app", "first", "-v", "image"}, [](const auto &actual) {
        REQUIRE(std::holds_alternative<first>(actual.nested.command));
        const auto &child = std::get<first>(actual.nested.command).nested;
        CHECK(child_calls == 2);
        CHECK(child.value == 2);
        CHECK(child.count == 1);
        CHECK(child.tail.empty());
    });
}
