#include "../support.hpp"
#include <variant>
namespace {
struct Child {
    [[= clap::long_arg("verbose")]] bool verbose = false;
    bool operator==(const Child &) const = default;
};
struct Args {
    [[= clap::long_arg("verbose")]] bool verbose = false;
    [[= clap::subcommand]] std::variant<Child> command;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("command selection switches option namespace", "[parse][stage17][command]") {
    parse_test::success(Args{true, Child{false}}, {"app", "--verbose", "child"});
    parse_test::success(Args{false, Child{true}}, {"app", "child", "--verbose"});
}

TEST_CASE("command scope has no parent or future-child fallback", "[parse][stage17][command]") {
    struct Leaf {
        [[= clap::long_arg("child-only")]] bool child = false;
        [[= clap::long_arg("shared")]] int number = 0;
        std::string data = "";
        bool operator==(const Leaf &) const = default;
    };
    struct Other {
        bool operator==(const Other &) const = default;
    };
    struct Root {
        [[= clap::long_arg("parent-only")]] bool parent = false;
        [[= clap::long_arg("shared")]] bool flag = false;
        [[= clap::subcommand]] std::variant<Leaf, Other> command;
        bool operator==(const Root &) const = default;
    };
    parse_test::error<Root>({"app", "leaf", "--parent-only"}, clap::parse_errc::unknown_option, 2,
                            "parent-only");
    parse_test::error<Root>({"app", "--child-only", "leaf"}, clap::parse_errc::unknown_option, 1,
                            "child-only");
    parse_test::success(
        Root{true, true, Leaf{true, 3, "other"}},
        {"app", "--parent-only", "--shared", "leaf", "--shared", "3", "--child-only", "other"});
}
