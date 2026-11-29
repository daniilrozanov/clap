#include "../support.hpp"
#include <variant>
namespace {
struct Grandchild {
    int value;
    bool operator==(const Grandchild &) const = default;
};
struct Child {
    [[= clap::subcommand]] std::variant<Grandchild> command;
    bool operator==(const Child &) const = default;
};
struct Args {
    [[= clap::subcommand]] std::variant<Child> command;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("nested commands share the input cursor", "[parse][stage17][command]") {
    parse_test::success(Args{Child{Grandchild{42}}}, {"app", "child", "grandchild", "42"});
}
TEST_CASE("nested conversion error uses original argv index", "[parse][stage17][command]") {
    parse_test::error<Args>({"app", "child", "grandchild", "bad"}, clap::parse_errc::invalid_value,
                            3, "value");
}

TEST_CASE("requiredness is checked only along the selected command path",
          "[parse][stage17][command]") {
    struct Unselected {
        [[= clap::long_arg]] int missing;
    };
    struct Root {
        [[= clap::long_arg]] std::string required;
        [[= clap::subcommand]] std::variant<Child, Unselected> command;
    };
    parse_test::inspect<Root>({"app", "--required", "set", "child", "grandchild", "2"},
                              [](const auto &actual) {
                                  CHECK(actual.required == "set");
                                  REQUIRE(std::holds_alternative<Child>(actual.command));
                                  const auto &child = std::get<Child>(actual.command);
                                  REQUIRE(std::holds_alternative<Grandchild>(child.command));
                                  CHECK(std::get<Grandchild>(child.command).value == 2);
                              });
    parse_test::error<Root>({"app", "child", "grandchild", "2"},
                            clap::parse_errc::missing_required_argument, std::nullopt, "required");
    parse_test::error<Root>({"app", "--required", "set", "child", "grandchild"},
                            clap::parse_errc::missing_required_argument, std::nullopt, "value");
    parse_test::error<Root>({"app", "--required", "set", "child"},
                            clap::parse_errc::missing_command, std::nullopt, "command");
}
