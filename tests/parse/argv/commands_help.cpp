#include "../support.hpp"
#include <variant>
namespace {
struct[[
    = clap::command_name("remove"), = clap::command_name("rm"),
    = clap::description("Remove selected files")
]] Remove {};
struct Args {
    [[= clap::long_arg("required")]] std::string required;
    [[ = clap::subcommand, = clap::value_name("ACTION") ]] std::variant<Remove> command;
};
} // namespace
TEST_CASE("child help bypasses parent missing required fields", "[parse][stage17][command][help]") {
    parse_test::argv_input input{"app", "rm", "--help"};
    auto result = clap::parse<Args>(input.argc(), input.argv());
    REQUIRE(result);
    REQUIRE(std::holds_alternative<clap::help_request>(*result));
    auto text = std::get<clap::help_request>(*result).text;
    CHECK(text.find("remove") != std::string_view::npos);
}

TEST_CASE("command help uses canonical paths rather than invocation aliases",
          "[parse][stage17][command][help]") {
    auto canonical = parse_test::help<Args>({"one", "remove", "--help"});
    auto alias = parse_test::help<Args>({"two", "rm", "--help"});
    REQUIRE(canonical);
    REQUIRE(alias);
    CHECK(*canonical == *alias);
    CHECK(parse_test::contains_context(*canonical, "args"));
    CHECK(canonical->find("remove") != std::string_view::npos);
    CHECK(canonical->find("Remove selected files") != std::string_view::npos);
}

TEST_CASE("root help returns before selecting a child", "[parse][stage17][command][help]") {
    auto text = parse_test::help<Args>({"app", "--help", "rm", "--unknown"});
    REQUIRE(text);
    CHECK(text->find("ACTION") != std::string_view::npos);
    CHECK(text->find("Remove selected files") != std::string_view::npos);
    CHECK(text->find("required") != std::string_view::npos);
}

TEST_CASE("immediate child error precedes parent missing required checks",
          "[parse][stage17][command][help]") {
    parse_test::error<Args>({"app", "rm", "--unknown", "--help"}, clap::parse_errc::unknown_option,
                            2, "unknown");
}

TEST_CASE("nested help includes the canonical ancestor path", "[parse][stage17][command][help]") {
    struct[[ = clap::command_name("remote"), = clap::command_name("r") ]] Remote {
        [[= clap::subcommand]] std::variant<Remove> command;
    };
    struct[[= clap::command_name("tool")]] Root {
        [[= clap::subcommand]] std::variant<Remote> command;
    };
    auto canonical = parse_test::help<Root>({"app", "remote", "remove", "--help"});
    auto aliases = parse_test::help<Root>({"other", "r", "rm", "--help"});
    REQUIRE(canonical);
    REQUIRE(aliases);
    CHECK(*canonical == *aliases);
    for (auto name : {"tool", "remote", "remove"})
        CHECK(canonical->find(name) != std::string_view::npos);
}
