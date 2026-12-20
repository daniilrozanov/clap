#include "../support.hpp"
#include <optional>
#include <vector>

namespace {
struct[[ = clap::command_name("tool"), = clap::description("Tool description") ]] Documented {
    [[ = clap::description("Source description"), = clap::value_name("SOURCE") ]] std::string source;
    [[
        = clap::short_arg('o'), = clap::short_arg('9'), = clap::long_arg("output"), = clap::long_arg("stdout", "-"),
        = clap::description("Output description"), = clap::value_name("DESTINATION")
    ]] std::string output = "private-runtime-default";
    [[ = clap::long_arg("quiet"), = clap::short_arg('1') ]] bool quiet = false;
    [[ = clap::long_arg("include"), = clap::value_name("DIRECTORY") ]] std::vector<std::string> include;
    [[ = clap::remainder, = clap::value_name("FORWARDED") ]] std::vector<std::string> rest;
};
struct[[= clap::command_name("tool")]] Required {
    [[= clap::long_arg("value")]] int value;
};
struct[[= clap::command_name("tool")]] Defaulted {
    [[= clap::long_arg("value")]] int value = 1;
};
struct[[= clap::command_name("tool")]] Collection {
    [[= clap::long_arg("value")]] std::vector<int> value;
};
} // namespace

TEST_CASE("categorized help agrees across parser constexpr runtime and alias paths", "[parse][help][headings]") {
    struct[[ = clap::command_name("run"), = clap::command_name("r"), = clap::help_heading("Actions:") ]] child {
        int input;
    };
    struct bundle {
        [[= clap::long_arg]] int limit;
        [[= clap::subcommand]] std::variant<child> command;
    };
    struct[[ = clap::command_name("tool"), = clap::help_heading("Parent only") ]] grouped {
        [[ = clap::flatten, = clap::help_heading("Bundle:") ]] bundle args;
    };
    struct[[= clap::command_name("tool")]] plain {
        [[= clap::flatten]] bundle args;
    };
    constexpr auto &schema = clap::detail::command_schema<grouped, clap::settings{}>;
    constexpr auto generated = clap::detail::static_text{clap::default_help{}(schema, "tool")};
    const auto root = parse_test::help<grouped>({"app", "--help"});
    REQUIRE(root);
    CHECK(*root == generated.view());
    CHECK(*root == clap::default_help{}(schema, "tool"));
    CHECK_FALSE(root->contains("Parent only"));
    const auto nested = parse_test::help<grouped>({"app", "r", "--help"});
    const auto target = parse_test::help<grouped>({"app", "help", "r"});
    REQUIRE(nested);
    REQUIRE(target);
    CHECK(*nested == *target);
    CHECK(*nested == clap::default_help{}(*schema.commands()[0].child, "tool run"));
    CHECK(nested->contains("Arguments:\n  INPUT (required)"));
    CHECK_FALSE(nested->contains("Bundle:"));
    CHECK_FALSE(nested->contains("Actions:"));
    constexpr auto &ungrouped = clap::detail::command_schema<plain, clap::settings{}>;
    CHECK(clap::default_help{}.usage(schema, "tool") == clap::default_help{}.usage(ungrouped, "tool"));
    static_assert(noexcept(clap::parse<grouped>(0, nullptr)) == noexcept(clap::parse<plain>(0, nullptr)));
    const auto check = [](const auto &result) {
        CHECK(result.args.limit == 7);
        CHECK(std::get<child>(result.args.command).input == 9);
    };
    parse_test::inspect<grouped>({"app", "--limit", "7", "r", "9"}, check);
    parse_test::inspect<plain>({"app", "--limit", "7", "r", "9"}, check);
    parse_test::error<grouped>({"app", "r", "9"}, clap::parse_errc::missing_required_argument, std::nullopt, "limit");
    parse_test::error<plain>({"app", "r", "9"}, clap::parse_errc::missing_required_argument, std::nullopt, "limit");
}

TEST_CASE("root help describes names actions labels and descriptions", "[parse][help]") {
    auto text = parse_test::help<Documented>({"ignored-executable", "--help"});
    REQUIRE(text);
    for (auto fragment : {"tool", "Tool description", "Source description", "SOURCE", "-o", "--output", "--stdout",
                          "DESTINATION", "--quiet", "--include", "DIRECTORY", "FORWARDED"}) {
        INFO("fragment: " << fragment);
        CHECK(text->find(fragment) != std::string_view::npos);
    }
    CHECK(text->find("private-runtime-default") == std::string_view::npos);
    CHECK(text->find("ignored-executable") == std::string_view::npos);
    CHECK(text->find("QUIET") == std::string_view::npos);
    CHECK(text->contains("-o, -9, --output DESTINATION, --stdout"));
    CHECK(text->contains("-1"));
    CHECK(text->contains("Output description"));
}

TEST_CASE("help preserves punctuation aliases and their value labels", "[parse][help]") {
    struct args {
        [[
            = clap::short_arg(','), = clap::short_arg('"'), = clap::short_arg('\\'), = clap::long_arg("output"),
            = clap::value_name("PATH")
        ]] std::string output;
        [[ = clap::short_arg('['), = clap::short_arg(']'), = clap::short_arg('|'), = clap::short_arg('#') ]] bool flag;
    };
    const auto text = parse_test::help<args>({"app", "--help"});
    REQUIRE(text);
    CHECK(text->contains("-,, -\", -\\, --output PATH"));
    CHECK(text->contains("-[, -], -|, -#"));
}

TEST_CASE("help distinguishes requiredness and collection repeatability", "[parse][help]") {
    auto required = parse_test::help<Required>({"app", "--help"});
    auto defaulted = parse_test::help<Defaulted>({"app", "--help"});
    auto collection = parse_test::help<Collection>({"app", "--help"});
    REQUIRE(required);
    REQUIRE(defaulted);
    REQUIRE(collection);
    CHECK(*required != *defaulted);
    CHECK(*defaulted != *collection);
}

TEST_CASE("flattened help matches direct declarations without wrapper entries", "[parse][help][flatten]") {
    struct leaves {
        [[ = clap::long_arg, = clap::description("Leaf option") ]] int limit = 3;
        std::string_view source;
    };
    struct nested {
        [[= clap::flatten]] leaves inner;
    };
    struct[[= clap::command_name("tool")]] flattened {
        [[= clap::long_arg]] bool before;
        [[= clap::flatten]] nested bundle;
        [[= clap::long_arg]] bool after;
    };
    struct[[= clap::command_name("tool")]] direct {
        [[= clap::long_arg]] bool before;
        [[ = clap::long_arg, = clap::description("Leaf option") ]] int limit = 3;
        std::string_view source;
        [[= clap::long_arg]] bool after;
    };
    const auto expanded = parse_test::help<flattened>({"app", "--help"});
    const auto ordinary = parse_test::help<direct>({"app", "--help"});
    REQUIRE(expanded);
    REQUIRE(ordinary);
    CHECK(*expanded == *ordinary);
    CHECK_FALSE(expanded->contains("bundle"));
    CHECK_FALSE(expanded->contains("inner"));
}

TEST_CASE("help describes positive positional minima and keeps zero optional", "[parse][help][min_items]") {
    struct Copy {
        [[ = clap::min_items(2), = clap::value_name("SOURCE") ]] std::vector<std::string> sources = {"default"};
        std::string destination;
    };
    const auto text = parse_test::help<Copy>({"app", "--help"});
    REQUIRE(text);
    CHECK(text->starts_with("Usage: copy [-h] SOURCE... DESTINATION\n"));
    CHECK(text->contains("SOURCE... (required) (repeatable) (minimum 2 items)"));
    struct Trailing {
        std::optional<std::string> prefix;
        [[= clap::min_items(1)]] std::vector<std::string> sources;
    };
    const auto trailing = parse_test::help<Trailing>({"app", "--help"});
    REQUIRE(trailing);
    CHECK(trailing->starts_with("Usage: trailing [-h] [PREFIX] SOURCES...\n"));
    CHECK(trailing->contains("(minimum 1 item)"));
    struct Zero {
        [[= clap::min_items(0)]] std::vector<std::string> sources;
        std::string destination;
    };
    const auto zero = parse_test::help<Zero>({"app", "--help"});
    REQUIRE(zero);
    CHECK(zero->starts_with("Usage: zero [-h] [SOURCES...] DESTINATION\n"));
    CHECK_FALSE(zero->contains("minimum"));
}

TEST_CASE("help text survives result and input destruction", "[parse][help]") {
    auto text = parse_test::help<Documented>({"app", "-h"});
    REQUIRE(text);
    auto again = parse_test::help<Documented>({"different", "--help"});
    REQUIRE(again);
    CHECK(*text == *again);
    CHECK(text->find("Tool description") != std::string_view::npos);
}

TEST_CASE("help describes enum choices and labels only value-taking aliases", "[parse][help]") {
    enum class Format {
        Json[[ = clap::enum_name, = clap::enum_name("application/json"), = clap::description("JSON document") ]],
        Text[[ = clap::enum_name, = clap::enum_name("plain"), = clap::description("Plain document") ]]
    };
    struct Args {
        [[ = clap::long_arg("format"), = clap::long_arg("json", Format::Json),
           = clap::value_name("FORMAT") ]] Format format = Format::Text;
    };
    auto text = parse_test::help<Args>({"app", "--help"});
    REQUIRE(text);
    for (auto fragment : {"application/json", "plain", "Plain document", "--format FORMAT", "--json"})
        CHECK(text->find(fragment) != std::string_view::npos);
    CHECK(text->contains("Choices: json application/json (JSON\n"
                         "                               document) text plain (Plain document)"));
    CHECK(text->find("--json FORMAT") == std::string_view::npos);
    enum class Empty : unsigned {
    };
    struct EmptyArgs {
        std::optional<Empty> empty;
    };
    const auto empty = parse_test::help<EmptyArgs>({"app", "--help"});
    REQUIRE(empty);
    CHECK(empty->contains("    Choices:\n"));
}

TEST_CASE("help formatter configuration selects independent static text", "[parse][help]") {
    constexpr clap::default_help first{
        .options = {.header = {"First manual"},
                    .footer = {"First footer"},
                    .options = {.title = "Flags!", .long_value_separator = clap::options::value_separator::equals},
                    .width = 20},
    };
    constexpr clap::default_help second{
        .options = {.footer = {"Second footer"}, .options = {.title = std::nullopt}, .width = 0},
    };
    static_assert(noexcept(clap::parse<Defaulted, clap::settings{}, first>(0, nullptr)));
    const auto first_text = parse_test::help<Defaulted, clap::settings{}, first>({"app", "-h"});
    const auto first_again = parse_test::help<Defaulted, clap::settings{}, first>({"other", "--help"});
    const auto second_text = parse_test::help<Defaulted, clap::settings{}, second>({"app", "--help"});
    REQUIRE(first_text);
    REQUIRE(first_again);
    REQUIRE(second_text);
    CHECK(*first_text == *first_again);
    CHECK(first_text->starts_with("First manual\n\nUsage: tool [--value\n"
                                  "            VALUE]\n"
                                  "            [-h]\n"));
    CHECK(first_text->ends_with("\nFirst footer\n"));
    CHECK(second_text->starts_with("Usage: tool [--value VALUE] [-h]\n"));
    CHECK(second_text->ends_with("\nSecond footer\n"));
    CHECK_FALSE(second_text->contains("First"));
    CHECK(first_text->contains("--value=VALUE"));
    CHECK(second_text->contains("--value VALUE"));
    CHECK(first_text->contains("Flags!\n"
                               "      --value=VALUE\n"
                               "    (optional)\n"
                               "  -h, --help\n"
                               "    Show help\n"));
    CHECK_FALSE(second_text->contains("Options:"));
    CHECK(second_text->contains("\n\n"
                                "      --value VALUE  (optional)\n"
                                "  -h, --help         Show help\n"));
}

TEST_CASE("hidden help sections retain option parsing and terminal requests in child scopes", "[parse][help]") {
    struct[[= clap::command_name("run")]] Run {
        [[= clap::long_arg("count")]] int count;
        std::string input;
    };
    struct[[= clap::command_name("app")]] Args {
        [[= clap::subcommand]] std::variant<Run> command;
    };
    constexpr clap::settings settings{.version = "1.0"};
    constexpr clap::default_help help{.options = {.options = {.show = false}, .show_arguments = false}};
    const auto root = parse_test::help<Args, settings, help>({"app", "--help"});
    REQUIRE(root);
    CHECK(root->starts_with("Usage: app [-h] [--version] COMMAND\n\nCommands:\n"));
    CHECK_FALSE(root->contains("Options:"));
    CHECK_FALSE(root->contains("Arguments:"));
    CHECK(root->contains("  run\n"));

    const auto child = parse_test::help<Args, settings, help>({"app", "run", "--help"});
    const auto target = parse_test::help<Args, settings, help>({"app", "help", "run"});
    REQUIRE(child);
    REQUIRE(target);
    CHECK(*child == "Usage: app run --count COUNT [-h] INPUT\n");
    CHECK(*target == *child);

    parse_test::argv_input input{"app", "run", "--count", "7", "file"};
    const auto result = clap::parse<Args, settings, help>(input.argc(), input.argv());
    REQUIRE(result);
    REQUIRE(std::holds_alternative<Args>(*result));
    const auto &run = std::get<Run>(std::get<Args>(*result).command);
    CHECK(run.count == 7);
    CHECK(run.input == "file");

    parse_test::argv_input missing{"app", "run", "file"};
    const auto error = clap::parse<Args, settings, help>(missing.argc(), missing.argv());
    REQUIRE_FALSE(error);
    CHECK(error.error().code == clap::parse_errc::missing_required_argument);

    parse_test::argv_input version{"app", "--version"};
    const auto terminal = clap::parse<Args, settings, help>(version.argc(), version.argv());
    REQUIRE(terminal);
    REQUIRE(std::holds_alternative<clap::version_request>(*terminal));
    CHECK(std::get<clap::version_request>(*terminal).text == "1.0");
}

TEST_CASE("a complete help callable receives the configured schema and canonical path", "[parse][help]") {
    struct compact_help {
        constexpr std::string operator()(const clap::help_schema &command, std::string_view path) const {
            return std::string(path) + ": " + std::string(command.fields().front().identifier.view()) + " / " +
                   std::string(command.help_bindings().front().name.view());
        }
    };
    constexpr clap::settings settings{.help_names = {clap::long_arg("assist")}};
    static_assert(noexcept(clap::parse<Defaulted, settings, compact_help{}>(0, nullptr)));
    const auto text = parse_test::help<Defaulted, settings, compact_help{}>({"ignored", "--assist"});
    REQUIRE(text);
    CHECK(*text == "tool: value / assist");
}
