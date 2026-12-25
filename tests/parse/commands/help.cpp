#include "../diagnostics/support.hpp"
#include <variant>
namespace {
struct[[ = clap::command_name("remove"), = clap::command_name("rm"), = clap::description("Remove selected files") ]]
    Remove {};
struct Args {
    [[= clap::long_arg("required")]] std::string required;
    [[ = clap::subcommand, = clap::value_name("ACTION") ]] std::variant<Remove> command;
};
} // namespace
TEST_CASE("command help uses canonical paths rather than invocation aliases", "[parse][command][help]") {
    const auto canonical = parse_test::help<Args>({"one", "remove", "--help"});
    const auto alias = parse_test::help<Args>({"two", "rm", "--help"});
    CHECK(canonical.starts_with("Usage: args --required REQUIRED remove [-h]\n"));
    CHECK(canonical.contains("Remove selected files"));
    CHECK(alias == canonical);
    const auto target = parse_test::help<Args>({"one", "help", "remove"});
    const auto target_alias = parse_test::help<Args>({"two", "help", "rm"});
    CHECK(target == canonical);
    CHECK(target_alias == canonical);
}

TEST_CASE("root help returns before selecting a child", "[parse][command][help]") {
    const auto text = parse_test::help<Args>({"app", "--help", "rm", "--unknown"});
    CHECK(text.contains("ACTION"));
    CHECK(text.contains("--required"));
    const auto command = parse_test::help<Args>({"app", "help"});
    CHECK(command == text);
    CHECK(text.contains("\nCommands:\n"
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
    const auto canonical = parse_test::help<Root>({"app", "remote", "remove", "--help"});
    const auto aliases = parse_test::help<Root>({"other", "r", "rm", "--help"});
    CHECK(canonical == aliases);
    CHECK(canonical.starts_with("Usage: tool remote remove "));
    const auto parent = parse_test::help<Root>({"app", "r", "help"});
    const auto parent_option = parse_test::help<Root>({"app", "remote", "--help"});
    CHECK(parent == parent_option);
    CHECK(parent.starts_with("Usage: tool remote "));
    CHECK(parent.contains("\n  help [COMMAND...]  "));
    CHECK_FALSE(canonical.contains("\nCommands:\n"));
    parse_test::error<Root>({"app", "r", "rm", "help"}, clap::parse_errc::unexpected_argument, 3, "help");
    const auto target_parent = parse_test::help<Root>({"app", "help", "r"});
    const auto target_child = parse_test::help<Root>({"app", "r", "help", "rm"});
    const auto target_path = parse_test::help<Root>({"app", "help", "r", "rm"});
    CHECK(target_parent == parent_option);
    CHECK(target_child == canonical);
    CHECK(target_path == canonical);
    parse_test::error<Root>({"app", "help", "rm"}, clap::parse_errc::unknown_command, 2, "'rm'");
    parse_test::error<Root>({"app", "r", "help", "r"}, clap::parse_errc::unknown_command, 3, "'r'");
    constexpr const char *targets[]{"missing", "RM", "r", "--help", "--", "help"};
    for (auto target : targets)
        parse_test::error<Root>({"app", "help", "r", target, "rm"}, clap::parse_errc::unknown_command, 3,
                                diagnostic_test::quoted(target));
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
    const auto canonical = parse_test::help<Root>({"app", "group", "list", "ref", "--help"});
    CHECK(canonical.starts_with("Usage: root group list ref [-h]\n"));
    const std::initializer_list<std::string_view> paths[]{
        {"app", "help", "group", "list", "ref"},
        {"app", "help", "group", "ls", "r"},
        {"app", "group", "help", "list", "ref"},
        {"app", "group", "ls", "help", "r"},
    };
    for (auto path : paths) {
        CAPTURE(path);
        CHECK(parse_test::help<Root>(path) == canonical);
    }
    const auto parent = parse_test::help<Root>({"app", "help", "group", "ls"});
    const auto parent_option = parse_test::help<Root>({"app", "group", "list", "--help"});
    CHECK(parent == parent_option);
}

TEST_CASE("help commands obey positional routing and earlier input errors", "[parse][command][help]") {
    struct Prefix {
        std::string project;
        [[= clap::subcommand]] std::variant<Remove> command;
    };
    const auto option = parse_test::help<Prefix>({"app", "--help"});
    const auto command = parse_test::help<Prefix>({"app", "project", "help"});
    CHECK(command == option);
    const auto target = parse_test::help<Prefix>({"app", "project", "help", "rm"});
    const auto target_option = parse_test::help<Prefix>({"app", "project", "rm", "--help"});
    CHECK(target == target_option);
    CHECK(target.starts_with("Usage: prefix PROJECT remove [-h]\n"));
    struct Root {
        [[= clap::subcommand]] std::variant<Prefix> command;
    };
    const auto prefix_target = parse_test::help<Root>({"app", "help", "prefix"});
    const auto prefix_option = parse_test::help<Root>({"app", "prefix", "--help"});
    CHECK(prefix_target == prefix_option);
    const auto nested_target = parse_test::help<Root>({"app", "help", "prefix", "rm"});
    const auto nested_option = parse_test::help<Root>({"app", "prefix", "project", "rm", "--help"});
    CHECK(nested_target == nested_option);
    CHECK(nested_target.starts_with("Usage: root prefix PROJECT remove [-h]\n"));
    parse_test::error<Prefix>({"app", "help"}, clap::parse_errc::missing_command, std::nullopt, "'COMMAND'");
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
    const auto nested = parse_test::help<Root>({"app", "help", "branch", "leaf"});
    CHECK(initialized == 0);
    CHECK(branch_initialized == 0);
    parse_test::help<Root>({"app", "help"});
    parse_test::help<Root>({"app", "branch", "help"});
    const auto branch = parse_test::help<Root>({"app", "help", "branch"});
    const auto branch_option = parse_test::help<Root>({"app", "branch", "--help"});
    CHECK(branch == branch_option);
    const auto leaf = parse_test::help<Root>({"app", "branch", "help", "leaf"});
    CHECK(nested == leaf);
    CHECK(leaf.starts_with("Usage: root --required REQUIRED branch --required REQUIRED leaf "));
    CHECK(leaf.contains("\n  REQUIRED (required)\n"));
    const auto sibling = parse_test::help<Root>({"app", "help", "leaf"});
    CHECK(sibling.starts_with("Usage: root --required REQUIRED leaf "));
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
    const auto target = parse_test::help<Relay>({"app", "lab", "help", "ch", "tx"});
    const auto selected = parse_test::help<Relay>({"app", "lab", "channel", "7", "send", "--help"});
    CHECK(target == selected);
    CHECK(target.starts_with("Usage: relay --profile CREDENTIAL WORKSPACE channel --profile BANDWIDTH ZONE\n"
                             "             send [--profile] [-h] DESTINATION\n"));
    constexpr clap::help_schema root{^^Relay};
    const auto &send = *root.commands().front().child->commands().front().child;
    CHECK(clap::default_help{}(send, "relay channel send") == target);
    CHECK(clap::default_help{}.usage(send, "custom path") == "Usage: custom path [--profile] [-h] DESTINATION\n");

    constexpr clap::default_help compact{.options = {.usage = clap::usage::compact, .width = 0}};
    const auto short_names = parse_test::help<Relay, {}, compact>({"app", "lab", "help", "ch", "tx"});
    CHECK(short_names.starts_with(
        "Usage: relay -p CREDENTIAL WORKSPACE channel -p BANDWIDTH ZONE send [-hp] DESTINATION\n"));

    constexpr clap::default_help summary{
        .options = {.usage = {.mode = clap::usage::mode::summary, .names = clap::usage::names::all}, .width = 0}};
    const auto choices = parse_test::help<Relay, {}, summary>({"app", "lab", "help", "ch", "tx"});
    CHECK(choices.starts_with("Usage: relay (--profile CREDENTIAL | -p CREDENTIAL) WORKSPACE channel "
                              "(--profile BANDWIDTH | -p BANDWIDTH) ZONE send [OPTIONS] DESTINATION\n"));
}

TEST_CASE("help targets reject unknown aliases and excess arguments in input order", "[parse][command][help]") {
    using namespace diagnostic_test;
    constexpr auto unknown = clap::parse_errc::unknown_command;
    constexpr auto extra = clap::parse_errc::unexpected_argument;
    constexpr auto context = clap::input_context::help_target;
    constexpr std::string_view targets[]{"missing", "RM", "--help", "-h", "--", "help"};
    for (auto target : targets)
        diagnostic<Args>({"app", "help", target}, expect(unknown, at(2, target), context), {quoted(target)});
    diagnostic<Args>({"app", "help", "missing", "extra"}, expect(unknown, at(2, "missing"), context), {"'missing'"});
    diagnostic<Args>({"app", "help", "rm", "extra", "later"}, expect(extra, at(3, "extra"), context), {"'extra'"});
    diagnostic<Args>({"app", "help", "rm", "--help"}, expect(extra, at(3, "--help"), context), {"'--help'"});
    diagnostic<Args>({"app", "help", "rm", "--"}, expect(extra, at(3, "--"), context), {"'--'"});

    const auto targeted =
        diagnostic<Args>({"app", "help", "rm", "extra"}, expect(extra, at(3, "extra"), context), {"'extra'"});
    const auto ordinary = diagnostic<Args>({"app", "rm", "extra"}, expect(extra, at(2, "extra")));
    CHECK(targeted.starts_with("args remove:"));
    CHECK(targeted == ordinary);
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
    const auto raw = parse_test::help<Root>({"app", "help", "raw"});
    CHECK(raw.starts_with("Usage: root raw [TAIL...]\n"));
    CHECK(raw.contains("[TAIL...] (optional) (raw tail)"));
    CHECK_FALSE(raw.contains("Options:"));
    CHECK_FALSE(raw.contains("--help"));
    struct EmptySelector {
        [[= clap::subcommand]] std::variant<std::monostate> command;
    };
    parse_test::error<EmptySelector>({"app", "help"}, clap::parse_errc::unknown_command, 1, "help");
    const auto text = parse_test::help<EmptySelector>({"app", "--help"});
    CHECK_FALSE(text.contains("\nCommands:\n"));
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
    CHECK(root == root_command);
    CHECK(root.contains("--color, --no-color"));
    CHECK(root.ends_with("\nEnd: tool\n"));

    const auto branch = parse_test::help<Root, settings, custom_help{}>({"app", "help", "b"});
    const auto branch_option = parse_test::help<Root, settings, custom_help{}>({"app", "branch", "--assist"});
    CHECK(branch == branch_option);
    CHECK(branch.contains("help [COMMAND...]"));
    CHECK(branch.ends_with("\nEnd: tool branch\n"));

    const auto nested = parse_test::help<Root, settings, custom_help{}>({"app", "b", "l", "-H"});
    const auto target = parse_test::help<Root, settings, custom_help{}>({"app", "help", "b", "l"});
    const auto relative = parse_test::help<Root, settings, custom_help{}>({"app", "b", "help", "l"});
    CHECK(nested == target);
    CHECK(nested == relative);
    CHECK(nested.starts_with("Usage: tool branch branch:--port PORT leaf [--value VALUE] [-H]\n"));
    CHECK(nested.contains("--value VALUE  (optional)\n"
                          "                     Field: value\n"));
    CHECK(nested.contains("-H, --assist"));
    CHECK(nested.ends_with("\nEnd: tool branch leaf\n"));
}
