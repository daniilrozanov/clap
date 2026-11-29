#include "../support.hpp"
#include <variant>
#include <vector>
namespace {
struct[[ = clap::command_name("add"), = clap::command_name("a") ]] Add {
    std::vector<std::string> files;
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
TEST_CASE("command selection uses canonical names and aliases", "[parse][stage17][command]") {
    parse_test::success(Args{Add{{"file"}}}, {"app", "add", "file"});
    parse_test::success(Args{Add{{"file"}}}, {"app", "a", "file"});
    parse_test::success(Args{List{}}, {"app", "list"});
    parse_test::success(Optional{std::monostate{}}, {"app"});
}
TEST_CASE("required command is not implicitly selected", "[parse][stage17][command]") {
    parse_test::error<Args>({"app"}, clap::parse_errc::missing_command, std::nullopt, "command");
    parse_test::error<Args>({"app", "unknown"}, clap::parse_errc::unknown_command, 1, "unknown");
}
