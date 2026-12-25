#include "../support.hpp"
#include <variant>
namespace program {
struct child {};
using selection = std::variant<child>;
void operator&(selection &) = delete;
struct app {
    [[= clap::subcommand]] selection command;
};
} // namespace program
namespace {
struct[[ = clap::command_name("add"), = clap::command_name("a") ]] Add {
    bool operator==(const Add &) const = default;
};
struct List {
    bool operator==(const List &) const = default;
};
struct Args {
    [[= clap::subcommand]] std::variant<Add, List> command;
    bool operator==(const Args &) const = default;
};
struct Optional {
    [[= clap::subcommand]] std::variant<std::monostate, Add, List> command;
    bool operator==(const Optional &) const = default;
};
} // namespace
TEST_CASE("command selection uses canonical names and aliases", "[parse][command]") {
    parse_test::success(Args{Add{}}, {"app", "add"});
    parse_test::success(Args{Add{}}, {"app", "a"});
    parse_test::success(Args{List{}}, {"app", "list"});
    parse_test::success(Optional{std::monostate{}}, {"app"});
    parse_test::inspect<program::app>(
        {"app", "child"}, [](const auto &args) { CHECK(std::holds_alternative<program::child>(args.command)); });
}

TEST_CASE("command aliases replace inferred names unless explicitly included", "[parse][command]") {
    struct[[= clap::command_name("delete")]] Remove {
        bool operator==(const Remove &) const = default;
    };
    struct[[ = clap::command_name, = clap::command_name("ls") ]] ShowList {
        bool operator==(const ShowList &) const = default;
    };
    struct Names {
        [[= clap::subcommand]] std::variant<Remove, ShowList> command;
        bool operator==(const Names &) const = default;
    };
    parse_test::success(Names{Remove{}}, {"app", "delete"});
    parse_test::success(Names{ShowList{}}, {"app", "show-list"});
    parse_test::success(Names{ShowList{}}, {"app", "ls"});
    constexpr std::string_view invalid[]{"remove", "Delete", "del"};
    for (auto token : invalid)
        parse_test::error<Names>({"app", token}, clap::parse_errc::unknown_command, 1, token);
}

TEST_CASE("selection follows the required positional prefix", "[parse][command]") {
    struct Prefix {
        std::string repository;
        [[= clap::long_arg("output")]] std::string output = "";
        [[= clap::subcommand]] std::variant<Add, List> command;
        bool operator==(const Prefix &) const = default;
    };
    parse_test::success(Prefix{"repo", "", Add{}}, {"app", "repo", "add"});
    parse_test::success(Prefix{"add", "", List{}}, {"app", "add", "list"});
    parse_test::success(Prefix{"repo", "add", List{}}, {"app", "--output", "add", "repo", "list"});
    parse_test::error<Prefix>({"app", "repo"}, clap::parse_errc::missing_command, std::nullopt, "'COMMAND'");
}
TEST_CASE("required command is not implicitly selected", "[parse][command]") {
    parse_test::error<Args>({"app"}, clap::parse_errc::missing_command, std::nullopt, "'COMMAND'");
    parse_test::error<Args>({"app", "unknown"}, clap::parse_errc::unknown_command, 1, "'unknown'");
}

TEST_CASE("optional selection still rejects unknown commands", "[parse][command]") {
    parse_test::error<Optional>({"app", "unknown"}, clap::parse_errc::unknown_command, 1, "'unknown'");
}

TEST_CASE("parent conversion failure does not search for a command", "[parse][command]") {
    struct NumericPrefix {
        int revision;
        [[= clap::subcommand]] std::variant<Add, List> command;
    };
    parse_test::error<NumericPrefix>({"app", "add", "list"}, clap::parse_errc::invalid_value, 1, "'REVISION'");
}
