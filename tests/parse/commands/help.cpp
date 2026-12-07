#include "../support.hpp"
#include <variant>
namespace {
struct[[ = clap::command_name("remove"), = clap::command_name("rm"), = clap::description("Remove selected files") ]]
    Remove {};
struct Args {
    [[= clap::long_arg("required")]] std::string required;
    [[ = clap::subcommand, = clap::value_name("ACTION") ]] std::variant<Remove> command;
};
} // namespace
TEST_CASE("child help bypasses parent missing required fields", "[parse][command][help]") {
    parse_test::argv_input input{"app", "rm", "--help"};
    auto result = clap::parse<Args>(input.argc(), input.argv());
    REQUIRE(result);
    REQUIRE(std::holds_alternative<clap::help_request>(*result));
    auto text = std::get<clap::help_request>(*result).text;
    CHECK(text.find("remove") != std::string_view::npos);
}

TEST_CASE("command help uses canonical paths rather than invocation aliases", "[parse][command][help]") {
    auto canonical = parse_test::help<Args>({"one", "remove", "--help"});
    auto alias = parse_test::help<Args>({"two", "rm", "--help"});
    REQUIRE(canonical);
    REQUIRE(alias);
    CHECK(*canonical == *alias);
    CHECK(parse_test::contains_context(*canonical, "args"));
    CHECK(canonical->find("remove") != std::string_view::npos);
    CHECK(canonical->find("Remove selected files") != std::string_view::npos);
}

TEST_CASE("root help returns before selecting a child", "[parse][command][help]") {
    auto text = parse_test::help<Args>({"app", "--help", "rm", "--unknown"});
    REQUIRE(text);
    CHECK(text->find("ACTION") != std::string_view::npos);
    CHECK(text->find("Remove selected files") != std::string_view::npos);
    CHECK(text->find("required") != std::string_view::npos);
    auto command = parse_test::help<Args>({"app", "help", "rm", "--unknown"});
    REQUIRE(command);
    CHECK(*command == *text);
    CHECK(text->find("\n  help  Show help\n") != std::string_view::npos);
}

TEST_CASE("immediate child error precedes parent missing required checks", "[parse][command][help]") {
    parse_test::error<Args>({"app", "rm", "--unknown", "--help"}, clap::parse_errc::unknown_option, 2, "unknown");
}

TEST_CASE("nested help includes the canonical ancestor path", "[parse][command][help]") {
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
    auto parent = parse_test::help<Root>({"app", "r", "help"});
    auto parent_option = parse_test::help<Root>({"app", "remote", "--help"});
    REQUIRE(parent);
    REQUIRE(parent_option);
    CHECK(*parent == *parent_option);
    CHECK(parent->find("Usage: tool remote ") != std::string_view::npos);
    CHECK(parent->find("\n  help  Show help\n") != std::string_view::npos);
    CHECK(canonical->find("\nCommands:\n") == std::string_view::npos);
    parse_test::error<Root>({"app", "r", "rm", "help"}, clap::parse_errc::unexpected_argument, 3, "help");
}

TEST_CASE("help commands obey positional routing and earlier input errors", "[parse][command][help]") {
    struct Prefix {
        std::string project;
        [[= clap::subcommand]] std::variant<Remove> command;
    };
    auto option = parse_test::help<Prefix>({"app", "--help"});
    auto command = parse_test::help<Prefix>({"app", "project", "help"});
    REQUIRE(option);
    REQUIRE(command);
    CHECK(*command == *option);
    parse_test::error<Prefix>({"app", "help"}, clap::parse_errc::missing_command, std::nullopt, "command");
    parse_test::inspect<Prefix>({"app", "help", "rm"}, [](const Prefix &args) { CHECK(args.project == "help"); });
    parse_test::error<Prefix>({"app", "project", "--", "help"}, clap::parse_errc::unexpected_argument, 3, "help");
    parse_test::error<Args>({"app", "--unknown", "help"}, clap::parse_errc::unknown_option, 1, "unknown");
    parse_test::inspect<Args>({"app", "--required", "help", "rm"},
                              [](const Args &args) { CHECK(args.required == "help"); });
}

TEST_CASE("help commands bypass ancestor requirements without constructing a child", "[parse][command][help]") {
    static int initialized;
    initialized = 0;
    struct Leaf {
        [[= clap::long_arg]] int value = ++initialized;
    };
    struct Branch {
        [[= clap::long_arg]] int required;
        [[= clap::subcommand]] std::variant<std::monostate, Leaf> command;
    };
    struct Root {
        [[= clap::long_arg]] int required;
        [[= clap::subcommand]] std::variant<std::monostate, Branch> command;
    };
    CHECK(noexcept(clap::parse<Root>(0, nullptr)));
    parse_test::help<Root>({"app", "help"});
    parse_test::help<Root>({"app", "branch", "help"});
    CHECK(initialized == 0);
}

TEST_CASE("leaf commands keep help as positional and raw data", "[parse][command][help]") {
    struct Text {
        std::string value;
    };
    struct Raw {
        [[= clap::remainder]] std::vector<std::string> tail;
    };
    struct Root {
        [[= clap::subcommand]] std::variant<Text, Raw> command;
    };
    parse_test::inspect<Root>({"app", "text", "help"}, [](const Root &args) {
        REQUIRE(std::holds_alternative<Text>(args.command));
        CHECK(std::get<Text>(args.command).value == "help");
    });
    parse_test::inspect<Root>({"app", "raw", "help", "--help"}, [](const Root &args) {
        REQUIRE(std::holds_alternative<Raw>(args.command));
        CHECK(std::get<Raw>(args.command).tail == std::vector<std::string>{"help", "--help"});
    });
    struct EmptySelector {
        [[= clap::subcommand]] std::variant<std::monostate> command;
    };
    parse_test::error<EmptySelector>({"app", "help"}, clap::parse_errc::unknown_command, 1, "help");
    auto text = parse_test::help<EmptySelector>({"app", "--help"});
    REQUIRE(text);
    CHECK(text->find("\nCommands:\n") == std::string_view::npos);
}
