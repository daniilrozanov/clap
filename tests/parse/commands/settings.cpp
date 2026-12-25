#include "../support.hpp"
#include <variant>

namespace {
constexpr clap::settings configured{
    .on_repeat = clap::repeat_policy::error, .negative_names = true, .help_names = {clap::long_arg("usage")}};
struct Child {
    [[= clap::long_arg("color")]] bool color = true;
    [[ = clap::long_arg("value"), = clap::on_repeat(clap::repeat_policy::last_wins) ]] int value = 0;
    [[= clap::long_arg("strict")]] int strict = 0;
    [[ = clap::long_arg("local"), = clap::negative_names(false) ]] bool local = true;
    bool operator==(const Child &) const = default;
};
struct Root {
    [[= clap::subcommand]] std::variant<Child> command;
    bool operator==(const Root &) const = default;
};
} // namespace

TEST_CASE("delimiter settings propagate to children with local overrides", "[parse][command][settings][delimiter]") {
    struct Leaf {
        [[= clap::long_arg]] std::vector<int> inherited;
        [[ = clap::long_arg, = clap::delimiter(",") ]] std::vector<int> local;
        [[= clap::delimiter(clap::no_delim)]] std::vector<std::string> raw_values;
        bool operator==(const Leaf &) const = default;
    };
    struct Tree {
        [[= clap::long_arg]] std::vector<int> inherited;
        [[= clap::subcommand]] std::variant<Leaf> command;
        bool operator==(const Tree &) const = default;
    };
    parse_test::success<Tree, clap::settings{.delimiter = ";"}>(
        Tree{{1, 2}, Leaf{{3, 4, 5}, {6, 7}, {"a;b"}}},
        {"app", "--inherited=1;2", "leaf", "--inherited=3;4", "--local=6,7", "a;b", "--inherited=5"});
}

TEST_CASE("global settings and field overrides apply inside children", "[parse][command][settings]") {
    parse_test::success<Root, configured>(Root{Child{false, 2, 0, true}},
                                          {"app", "child", "--no-color", "--value", "1", "--value", "2"});
    parse_test::error<Root, configured>({"app", "child", "--strict", "1", "--strict", "2"},
                                        clap::parse_errc::repeated_argument, 4, "--strict");
    parse_test::error<Root, configured>({"app", "child", "--no-local"}, clap::parse_errc::unknown_option, 2,
                                        "--no-local");
}

TEST_CASE("custom help option names propagate to children without renaming the help command",
          "[parse][command][settings]") {
    const auto child_option = parse_test::help<Root, configured>({"app", "child", "--usage"});
    const auto child_target = parse_test::help<Root, configured>({"app", "help", "child"});
    CHECK(child_target == child_option);
    const auto option = parse_test::help<Root, configured>({"app", "--usage"});
    const auto command = parse_test::help<Root, configured>({"app", "help"});
    CHECK(command == option);
    parse_test::error<Root, configured>({"app", "usage"}, clap::parse_errc::unknown_command, 1, "usage");
    parse_test::error<Root, configured>({"app", "help", "--usage"}, clap::parse_errc::unknown_command, 2, "--usage");
    parse_test::error<Root, configured>({"app", "child", "--help"}, clap::parse_errc::unknown_option, 2, "--help");
}

TEST_CASE("only enabled help reserves the name of a child command", "[parse][command][settings]") {
    constexpr clap::settings disabled{.help = false};
    struct Help {};
    struct single {
        [[= clap::subcommand]] std::variant<Help> command;
    };
    struct Branch {
        [[= clap::subcommand]] std::variant<std::monostate, Help> command;
    };
    struct Tree {
        [[= clap::subcommand]] std::variant<Help, Branch> command;
    };
    CHECK(parse_test::help<Help>({"app", "--help"}).starts_with("Usage: help "));
    parse_test::error<single, disabled>({"app"}, clap::parse_errc::missing_command, std::nullopt, "'COMMAND'");
    parse_test::inspect<Tree, disabled>({"app", "help"},
                                        [](const Tree &args) { CHECK(std::holds_alternative<Help>(args.command)); });
    parse_test::inspect<Tree, disabled>({"app", "branch", "help"}, [](const Tree &args) {
        REQUIRE(std::holds_alternative<Branch>(args.command));
        CHECK(std::holds_alternative<Help>(std::get<Branch>(args.command).command));
    });
    parse_test::error<Root, disabled>({"app", "help"}, clap::parse_errc::unknown_command, 1, "help");
    parse_test::error<Tree, disabled>({"app", "branch", "--help"}, clap::parse_errc::unknown_option, 2, "--help");
}
