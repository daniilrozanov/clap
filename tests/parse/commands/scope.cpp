#include "../support.hpp"
#include <cstdint>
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
TEST_CASE("command selection switches option namespace", "[parse][command]") {
    parse_test::success(Args{true, Child{false}}, {"app", "--verbose", "child"});
    parse_test::success(Args{false, Child{true}}, {"app", "child", "--verbose"});
}

TEST_CASE("a flattened enum selection and a child selection can reuse the same flags", "[parse][command][enum]") {
    enum class mode : std::uint8_t {
        fast,
        safe
    };
    struct options {
        [[= clap::enum_flags]] mode selection;
    };
    struct root {
        [[= clap::flatten]] options parent;
        [[= clap::subcommand]] std::variant<options> command;
    };
    constexpr clap::settings strict{.on_repeat = clap::repeat_policy::error};
    parse_test::inspect<root, strict>({"app", "--fast", "options", "--safe"}, [](const auto &actual) {
        CHECK(actual.parent.selection == mode::fast);
        CHECK(std::get<options>(actual.command).selection == mode::safe);
    });
    parse_test::error<root>({"app", "options", "--fast"}, clap::parse_errc::missing_required_argument, std::nullopt,
                            "selection");
}

TEST_CASE("command scope has no parent or future-child fallback", "[parse][command]") {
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
    parse_test::error<Root>({"app", "leaf", "--parent-only"}, clap::parse_errc::unknown_option, 2, "parent-only");
    parse_test::error<Root>({"app", "--child-only", "leaf"}, clap::parse_errc::unknown_option, 1, "child-only");
    parse_test::success(Root{true, true, Leaf{true, 3, "other"}},
                        {"app", "--parent-only", "--shared", "leaf", "--shared", "3", "--child-only", "other"});
}

TEST_CASE("digit aliases and negative-looking tokens follow the active command scope", "[parse][command][short]") {
    struct leaf {
        [[= clap::short_arg('1')]] int value = 0;
        [[= clap::short_arg('2')]] bool child;
        std::vector<int> values;
        bool operator==(const leaf &) const = default;
    };
    struct root {
        [[= clap::short_arg('1')]] bool flag;
        [[= clap::short_arg('9')]] bool parent;
        [[= clap::subcommand]] std::variant<leaf> command;
        bool operator==(const root &) const = default;
    };
    constexpr clap::settings options{.on_repeat = clap::repeat_policy::error, .help_names = {clap::short_arg('8')}};
    parse_test::success<root, options>(root{true, false, leaf{2, true, {-10}}},
                                       {"app", "-1", "leaf", "-12", "-2", "--", "-10"});
    parse_test::error<root, options>({"app", "-2", "leaf"}, clap::parse_errc::unknown_option, 1, "-2");
    parse_test::error<root, options>({"app", "leaf", "-9"}, clap::parse_errc::unknown_option, 2, "-9");
    parse_test::error<root, options>({"app", "-.5", "leaf"}, clap::parse_errc::unknown_option, 1, "-.5");
    parse_test::error<root, options>({"app", "leaf", "-.5"}, clap::parse_errc::unknown_option, 2, "-.5");
    parse_test::error<root, options>({"app", "leaf", "-12", "-13"}, clap::parse_errc::repeated_argument, 3, "1");
    const auto text = parse_test::help<root, options>({"app", "leaf", "-8"});
    REQUIRE(text);
    CHECK(text->starts_with("Usage: root leaf "));
}

TEST_CASE("punctuation aliases follow command scopes and the separator", "[parse][command][short]") {
    struct child {
        [[= clap::short_arg('@')]] int value = 0;
        std::vector<std::string> tokens;
        bool operator==(const child &) const = default;
    };
    struct root {
        [[ = clap::short_arg('@'), = clap::short_arg('^') ]] bool flag;
        [[= clap::subcommand]] std::variant<child> command;
        bool operator==(const root &) const = default;
    };
    parse_test::success(root{true, child{3, {"-@", "-", "--"}}}, {"app", "-@", "child", "-@3", "--", "-@", "-", "--"});
    parse_test::error<root>({"app", "child", "-^"}, clap::parse_errc::unknown_option, 2, "-^");
}
