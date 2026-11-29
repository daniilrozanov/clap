#include "../support.hpp"
#include <variant>

namespace {
struct Leaf {
    int value;
    bool operator==(const Leaf &) const = default;
};
struct Child {
    [[= clap::subcommand]] std::variant<Leaf> command;
    bool operator==(const Child &) const = default;
};
struct Root {
    [[= clap::subcommand]] std::variant<Child> command;
    bool operator==(const Root &) const = default;
};
} // namespace
TEST_CASE("span nested commands preserve the original index base", "[parse][stage17][span]") {
    parse_test::equivalent(Root{Child{Leaf{3}}}, {"app", "child", "leaf", "3"});
    parse_test::equivalent_error<Root>({"app", "child", "leaf", "bad"},
                                       clap::parse_errc::invalid_value, 3, "value");
    parse_test::equivalent_error<Root>({"app", "child", "unknown"},
                                       clap::parse_errc::unknown_command, 2, "unknown");
}
