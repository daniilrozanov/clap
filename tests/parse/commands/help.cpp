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
    auto target = parse_test::help<Args>({"one", "help", "remove"});
    auto target_alias = parse_test::help<Args>({"two", "help", "rm"});
    REQUIRE(target);
    REQUIRE(target_alias);
    CHECK(*target == *canonical);
    CHECK(*target_alias == *canonical);
}

TEST_CASE("root help returns before selecting a child", "[parse][command][help]") {
    auto text = parse_test::help<Args>({"app", "--help", "rm", "--unknown"});
    REQUIRE(text);
    CHECK(text->find("ACTION") != std::string_view::npos);
    CHECK(text->find("Remove selected files") != std::string_view::npos);
    CHECK(text->find("required") != std::string_view::npos);
    auto command = parse_test::help<Args>({"app", "help"});
    REQUIRE(command);
    CHECK(*command == *text);
    CHECK(text->find("\n  help [COMMAND...]  ") != std::string_view::npos);
    CHECK(text->contains("\nCommands:\n"
                         "  remove, rm         Remove selected files\n"
                         "  help [COMMAND...]  Show help for this command or a subcommand\n"));
}

TEST_CASE("immediate child error precedes parent missing required checks", "[parse][command][help]") {
    parse_test::error<Args>({"app", "rm", "--unknown", "--help"}, clap::parse_errc::unknown_option, 2, "--unknown");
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
    constexpr const char *names[]{"tool", "remote", "remove"};
    for (auto name : names)
        CHECK(canonical->find(name) != std::string_view::npos);
    auto parent = parse_test::help<Root>({"app", "r", "help"});
    auto parent_option = parse_test::help<Root>({"app", "remote", "--help"});
    REQUIRE(parent);
    REQUIRE(parent_option);
    CHECK(*parent == *parent_option);
    CHECK(parent->find("Usage: tool remote ") != std::string_view::npos);
    CHECK(parent->find("\n  help [COMMAND...]  ") != std::string_view::npos);
    CHECK(canonical->find("\nCommands:\n") == std::string_view::npos);
    parse_test::error<Root>({"app", "r", "rm", "help"}, clap::parse_errc::unexpected_argument, 3, "help");
    auto target_parent = parse_test::help<Root>({"app", "help", "r"});
    auto target_child = parse_test::help<Root>({"app", "r", "help", "rm"});
    auto target_path = parse_test::help<Root>({"app", "help", "r", "rm"});
    REQUIRE(target_parent);
    REQUIRE(target_child);
    REQUIRE(target_path);
    CHECK(*target_parent == *parent_option);
    CHECK(*target_child == *canonical);
    CHECK(*target_path == *canonical);
    parse_test::error<Root>({"app", "help", "rm"}, clap::parse_errc::unknown_command, 2, "rm");
    parse_test::error<Root>({"app", "r", "help", "r"}, clap::parse_errc::unknown_command, 3, "r");
    constexpr const char *targets[]{"missing", "RM", "r", "--help", "--", "help"};
    for (auto target : targets)
        parse_test::error<Root>({"app", "help", "r", target, "rm"}, clap::parse_errc::unknown_command, 3, target);
    parse_test::error<Root>({"app", "help", "r", "rm", "extra", "later"}, clap::parse_errc::unexpected_argument, 4,
                            "extra");
}

TEST_CASE("help paths resolve descendants from any command level", "[parse][command][help]") {
    struct[[ = clap::command_name("ref"), = clap::command_name("r") ]] Ref {};
    struct[[ = clap::command_name("list"), = clap::command_name("ls") ]] List {
        [[= clap::subcommand]] std::variant<Ref> command;
    };
    struct Group {
        [[= clap::subcommand]] std::variant<List> command;
    };
    struct Root {
        [[= clap::subcommand]] std::variant<Group> command;
    };
    auto canonical = parse_test::help<Root>({"app", "group", "list", "ref", "--help"});
    REQUIRE(canonical);
    CHECK(canonical->find("Usage: root group list ref [-h]\n") != std::string_view::npos);
    const std::initializer_list<std::string_view> paths[]{
        {"app", "help", "group", "list", "ref"},
        {"app", "help", "group", "ls", "r"},
        {"app", "group", "help", "list", "ref"},
        {"app", "group", "ls", "help", "r"},
    };
    for (auto path : paths) {
        auto text = parse_test::help<Root>(path);
        REQUIRE(text);
        CHECK(*text == *canonical);
    }
    auto parent = parse_test::help<Root>({"app", "help", "group", "ls"});
    auto parent_option = parse_test::help<Root>({"app", "group", "list", "--help"});
    REQUIRE(parent);
    REQUIRE(parent_option);
    CHECK(*parent == *parent_option);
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
    auto target = parse_test::help<Prefix>({"app", "project", "help", "rm"});
    auto target_option = parse_test::help<Prefix>({"app", "project", "rm", "--help"});
    REQUIRE(target);
    REQUIRE(target_option);
    CHECK(*target == *target_option);
    CHECK(target->starts_with("Usage: prefix PROJECT remove [-h]\n"));
    struct Root {
        [[= clap::subcommand]] std::variant<Prefix> command;
    };
    auto prefix_target = parse_test::help<Root>({"app", "help", "prefix"});
    auto prefix_option = parse_test::help<Root>({"app", "prefix", "--help"});
    REQUIRE(prefix_target);
    REQUIRE(prefix_option);
    CHECK(*prefix_target == *prefix_option);
    auto nested_target = parse_test::help<Root>({"app", "help", "prefix", "rm"});
    auto nested_option = parse_test::help<Root>({"app", "prefix", "project", "rm", "--help"});
    REQUIRE(nested_target);
    REQUIRE(nested_option);
    CHECK(*nested_target == *nested_option);
    CHECK(nested_target->starts_with("Usage: root prefix PROJECT remove [-h]\n"));
    parse_test::error<Prefix>({"app", "help"}, clap::parse_errc::missing_command, std::nullopt, "command");
    parse_test::inspect<Prefix>({"app", "help", "rm"}, [](const Prefix &args) { CHECK(args.project == "help"); });
    parse_test::error<Prefix>({"app", "project", "--", "help"}, clap::parse_errc::command_recognition_disabled, 3,
                              "help");
    parse_test::error<Args>({"app", "--unknown", "help"}, clap::parse_errc::unknown_option, 1, "--unknown");
    parse_test::error<Args>({"app", "--unknown", "help", "rm"}, clap::parse_errc::unknown_option, 1, "--unknown");
    parse_test::inspect<Args>({"app", "--required", "help", "rm"},
                              [](const Args &args) { CHECK(args.required == "help"); });
}

TEST_CASE("help commands bypass ancestor requirements without constructing a child", "[parse][command][help]") {
    static int initialized;
    static int branch_initialized;
    initialized = 0;
    branch_initialized = 0;
    struct Leaf {
        int required;
        [[= clap::long_arg]] int value = ++initialized;
    };
    struct Branch {
        [[= clap::long_arg]] int required;
        [[= clap::long_arg]] int value = ++branch_initialized;
        [[= clap::subcommand]] std::variant<std::monostate, Leaf> command;
    };
    struct Root {
        [[= clap::long_arg]] int required;
        [[= clap::subcommand]] std::variant<std::monostate, Leaf, Branch> command;
    };
    CHECK(noexcept(clap::parse<Root>(0, nullptr)));
    auto nested = parse_test::help<Root>({"app", "help", "branch", "leaf"});
    REQUIRE(nested);
    CHECK(initialized == 0);
    CHECK(branch_initialized == 0);
    parse_test::help<Root>({"app", "help"});
    parse_test::help<Root>({"app", "branch", "help"});
    auto branch = parse_test::help<Root>({"app", "help", "branch"});
    auto branch_option = parse_test::help<Root>({"app", "branch", "--help"});
    REQUIRE(branch);
    REQUIRE(branch_option);
    CHECK(*branch == *branch_option);
    auto leaf = parse_test::help<Root>({"app", "branch", "help", "leaf"});
    REQUIRE(leaf);
    CHECK(*nested == *leaf);
    CHECK(leaf->starts_with("Usage: root --required REQUIRED branch --required REQUIRED leaf "));
    CHECK(leaf->contains("\n  REQUIRED (required)\n"));
    auto sibling = parse_test::help<Root>({"app", "help", "leaf"});
    REQUIRE(sibling);
    CHECK(sibling->starts_with("Usage: root --required REQUIRED leaf "));
    CHECK(initialized == 0);
}

TEST_CASE("child usage keeps required options and positional prefixes in their own scopes", "[parse][command][help]") {
    struct[[ = clap::command_name("send"), = clap::command_name("tx") ]] Send {
        [[ = clap::long_arg("profile"), = clap::short_arg('p') ]] bool measure;
        std::string_view destination;
    };
    struct[[ = clap::command_name("channel"), = clap::command_name("ch") ]] Channel {
        unsigned zone;
        [[= clap::subcommand]] std::variant<std::monostate, Send> action;
        [[ = clap::long_arg("profile"), = clap::short_arg('p'), = clap::value_name("BANDWIDTH") ]] unsigned rate;
    };
    struct Relay {
        std::string_view workspace;
        [[= clap::long_arg]] bool trace;
        [[ = clap::long_arg("profile"), = clap::short_arg('p'),
           = clap::value_name("CREDENTIAL") ]] std::string_view key;
        [[= clap::subcommand]] std::variant<Channel> command;
    };
    auto target = parse_test::help<Relay>({"app", "lab", "help", "ch", "tx"});
    auto selected = parse_test::help<Relay>({"app", "lab", "channel", "7", "send", "--help"});
    REQUIRE(target);
    REQUIRE(selected);
    CHECK(*target == *selected);
    CHECK(target->starts_with("Usage: relay --profile CREDENTIAL WORKSPACE channel --profile BANDWIDTH ZONE\n"
                              "             send [--profile] [-h] DESTINATION\n"));
    constexpr clap::help_schema root{^^Relay};
    const auto &send = *root.commands().front().child->commands().front().child;
    CHECK(clap::default_help{}(send, "relay channel send") == *target);
    CHECK(clap::default_help{}.usage(send, "custom path") == "Usage: custom path [--profile] [-h] DESTINATION\n");

    constexpr clap::default_help compact{.options = {.usage = clap::usage::compact, .width = 0}};
    auto short_names = parse_test::help<Relay, {}, compact>({"app", "lab", "help", "ch", "tx"});
    REQUIRE(short_names);
    CHECK(short_names->starts_with(
        "Usage: relay -p CREDENTIAL WORKSPACE channel -p BANDWIDTH ZONE send [-hp] DESTINATION\n"));

    constexpr clap::default_help summary{
        .options = {.usage = {.mode = clap::usage::mode::summary, .names = clap::usage::names::all}, .width = 0}};
    auto choices = parse_test::help<Relay, {}, summary>({"app", "lab", "help", "ch", "tx"});
    REQUIRE(choices);
    CHECK(choices->starts_with("Usage: relay (--profile CREDENTIAL | -p CREDENTIAL) WORKSPACE channel "
                               "(--profile BANDWIDTH | -p BANDWIDTH) ZONE send [OPTIONS] DESTINATION\n"));
}

TEST_CASE("help targets reject unknown aliases and excess arguments in input order", "[parse][command][help]") {
    constexpr auto unknown = clap::parse_errc::unknown_command;
    constexpr auto extra = clap::parse_errc::unexpected_argument;
    parse_test::error<Args>({"app", "help", "missing"}, unknown, 2, "missing");
    parse_test::error<Args>({"app", "help", "RM"}, unknown, 2, "RM");
    parse_test::error<Args>({"app", "help", "missing", "extra"}, unknown, 2, "missing");
    parse_test::error<Args>({"app", "help", "--help"}, unknown, 2, "--help");
    parse_test::error<Args>({"app", "help", "-h"}, unknown, 2, "-h");
    parse_test::error<Args>({"app", "help", "--"}, unknown, 2, "--");
    parse_test::error<Args>({"app", "help", "help"}, unknown, 2, "help");
    parse_test::error<Args>({"app", "help", "rm", "extra", "later"}, extra, 3, "extra");
    parse_test::error<Args>({"app", "help", "rm", "--help"}, extra, 3, "--help");
    parse_test::error<Args>({"app", "help", "rm", "--"}, extra, 3, "--");

    parse_test::argv_input targeted{"app", "help", "rm", "extra"};
    parse_test::argv_input ordinary{"app", "rm", "extra"};
    auto targeted_result = clap::parse<Args>(targeted.argc(), targeted.argv());
    auto ordinary_result = clap::parse<Args>(ordinary.argc(), ordinary.argv());
    REQUIRE_FALSE(targeted_result);
    REQUIRE_FALSE(ordinary_result);
    const auto &targeted_error = targeted_result.error();
    const auto &ordinary_error = ordinary_result.error();
    CHECK(targeted_error.code() == ordinary_error.code());
    CHECK(targeted_error.context() == clap::input_context::help_target);
    CHECK(ordinary_error.context() == clap::input_context::ordinary);
    REQUIRE(targeted_error.location());
    REQUIRE(ordinary_error.location());
    CHECK(targeted_error.location()->fragment() == ordinary_error.location()->fragment());
    const auto text = targeted_error.to_string();
    CHECK(text.starts_with("args remove:"));
    CHECK(text == ordinary_error.to_string());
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
    auto raw = parse_test::help<Root>({"app", "help", "raw"});
    REQUIRE(raw);
    CHECK(raw->starts_with("Usage: root raw [TAIL...]\n"));
    CHECK(raw->contains("[TAIL...] (optional) (raw tail)"));
    CHECK_FALSE(raw->contains("Options:"));
    CHECK_FALSE(raw->contains("--help"));
    struct EmptySelector {
        [[= clap::subcommand]] std::variant<std::monostate> command;
    };
    parse_test::error<EmptySelector>({"app", "help"}, clap::parse_errc::unknown_command, 1, "help");
    auto text = parse_test::help<EmptySelector>({"app", "--help"});
    REQUIRE(text);
    CHECK(text->find("\nCommands:\n") == std::string_view::npos);
}

TEST_CASE("custom help steps follow selected schemas through aliases and target paths", "[parse][command][help]") {
    struct[[ = clap::command_name("leaf"), = clap::command_name("l") ]] Leaf {
        [[= clap::long_arg("value")]] int value = 1;
    };
    struct[[ = clap::command_name("branch"), = clap::command_name("b") ]] Branch {
        [[= clap::long_arg]] int port;
        [[= clap::subcommand]] std::variant<std::monostate, Leaf> command;
    };
    struct[[= clap::command_name("tool")]] Root {
        [[= clap::long_arg("color")]] bool color = false;
        [[= clap::subcommand]] std::variant<std::monostate, Branch> command;
    };
    struct custom_help : clap::default_help {
        constexpr std::string field_usage(const clap::help_schema &command, const clap::help_field &field) const {
            auto text = clap::default_help::field_usage(command, field);
            if (field.identifier.view() == "port")
                return std::string(command.names().front().view()) + ":" + text;
            return text;
        }
        constexpr clap::help_item field(const clap::help_schema &command, const clap::help_field &field) const {
            auto item = clap::default_help::field(command, field);
            item.description += "\nField: " + std::string(field.identifier.view());
            return item;
        }
        constexpr std::string footer(const clap::help_schema &, std::string_view path) const {
            return "End: " + std::string(path);
        }
    };
    constexpr clap::settings settings{
        .negative_names = true,
        .help_names = {clap::short_arg('H'), clap::long_arg("assist")},
    };
    static_assert(noexcept(clap::parse<Root, settings, custom_help{}>(0, nullptr)));
    const auto root = parse_test::help<Root, settings, custom_help{}>({"app", "-H"});
    const auto root_command = parse_test::help<Root, settings, custom_help{}>({"app", "help"});
    REQUIRE(root);
    REQUIRE(root_command);
    CHECK(*root == *root_command);
    CHECK(root->contains("--color, --no-color"));
    CHECK(root->ends_with("\nEnd: tool\n"));

    const auto branch = parse_test::help<Root, settings, custom_help{}>({"app", "help", "b"});
    const auto branch_option = parse_test::help<Root, settings, custom_help{}>({"app", "branch", "--assist"});
    REQUIRE(branch);
    REQUIRE(branch_option);
    CHECK(*branch == *branch_option);
    CHECK(branch->contains("help [COMMAND...]"));
    CHECK(branch->ends_with("\nEnd: tool branch\n"));

    const auto nested = parse_test::help<Root, settings, custom_help{}>({"app", "b", "l", "-H"});
    const auto target = parse_test::help<Root, settings, custom_help{}>({"app", "help", "b", "l"});
    const auto relative = parse_test::help<Root, settings, custom_help{}>({"app", "b", "help", "l"});
    REQUIRE(nested);
    REQUIRE(target);
    REQUIRE(relative);
    CHECK(*nested == *target);
    CHECK(*nested == *relative);
    CHECK(nested->starts_with("Usage: tool branch branch:--port PORT leaf [--value VALUE] [-H]\n"));
    CHECK(nested->contains("--value VALUE  (optional)\n"
                           "                     Field: value\n"));
    CHECK(nested->contains("-H, --assist"));
    CHECK(nested->ends_with("\nEnd: tool branch leaf\n"));
}
