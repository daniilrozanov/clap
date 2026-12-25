#include "../support.hpp"
#include <cstdint>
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
    parse_test::error<grouped>({"app", "r", "9"}, clap::parse_errc::missing_required_argument, std::nullopt, "--limit");
    parse_test::error<plain>({"app", "r", "9"}, clap::parse_errc::missing_required_argument, std::nullopt, "--limit");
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
    struct flags {
        [[
            = clap::long_arg("json", Format::Json), = clap::long_arg("text", Format::Text),
            = clap::description("Set format")
        ]] std::optional<Format>
            format;
    };
    const auto actions = parse_test::help<flags>({"app", "--help"});
    REQUIRE(actions);
    CHECK(actions->contains("--json, --text  (optional)  Set format"));
    CHECK_FALSE(actions->contains("Choices:"));
    constexpr clap::help_schema schema{^^flags};
    CHECK(schema.fields().front().is_enum);
    CHECK(schema.fields().front().choices.view().size() == 2);
    enum class Empty : unsigned {
    };
    struct EmptyArgs {
        std::optional<Empty> empty;
    };
    const auto empty = parse_test::help<EmptyArgs>({"app", "--help"});
    REQUIRE(empty);
    CHECK(empty->contains("    Choices:\n"));
}

TEST_CASE("enum help distinguishes empty and spaced aliases and omits embedded nulls", "[parse][help][enum]") {
    enum class mode : std::uint8_t {
        automatic[[ = clap::enum_name(""), = clap::enum_name(" "), = clap::description("Automatic") ]],
        manual[[ = clap::enum_name("by hand"), = clap::enum_name(" padded "), = clap::enum_name("not\0possible") ]],
        literal[[= clap::enum_name("\\x20")]],
        hidden[[ = clap::enum_name("x\0y"), = clap::description("Unreachable") ]]
    };
    struct args {
        mode input;
    };
    const auto text = parse_test::help<args>({"app", "--help"});
    REQUIRE(text);
    CHECK(text->contains(R"(Choices: "" "\x20" (Automatic) "by\x20hand" "\x20padded\x20" "\\x20")"
                         "\n"));
    CHECK_FALSE(text->contains('\0'));
    CHECK_FALSE(text->contains("Unreachable"));
    parse_test::inspect<args>({"app", ""}, [](const auto &result) { CHECK(result.input == mode::automatic); });
    parse_test::inspect<args>({"app", " "}, [](const auto &result) { CHECK(result.input == mode::automatic); });
}

TEST_CASE("wrapped enum option choices preserve spaces at line breaks", "[parse][help][enum]") {
    enum class mode : std::uint8_t {
        spaced[[= clap::enum_name("abcde f g")]],
        joined[[= clap::enum_name("abcdef g")]]
    };
    struct args {
        [[ = clap::short_arg('m'), = clap::value_name("M") ]] mode input;
    };
    constexpr clap::help_schema schema{^^args,
                                       {
                                           .help = false}};
    constexpr clap::default_help narrow{.options = {.width = 14, .show_properties = false}};
    const auto text = narrow.options_section(schema);
    CHECK(text.contains("\"abcde\n        \\x20f"));
    CHECK(text.contains("\"abcde\n        f\\x20g"));
}

TEST_CASE("enum help follows each vector's effective delimiter", "[parse][help][enum][delimiter]") {
    enum class codec : std::uint8_t {
        a,
        b,
        pair[[ = clap::enum_name("a,b"), = clap::enum_name("a;b"), = clap::description("Pair") ]]
    };
    struct args {
        [[= clap::long_arg]] std::vector<codec> audio;
        [[ = clap::long_arg, = clap::no_delim ]] std::vector<codec> alternate;
        [[= clap::delimiter(";")]] std::vector<codec> preview;
    };
    constexpr clap::default_help help{.options = {.width = 0}};
    const auto text = parse_test::help<args, clap::settings{}, help>({"app", "--help"});
    REQUIRE(text);
    CHECK(text->contains("(split on \",\")"));
    CHECK(text->contains("(one per token)"));
    CHECK(text->contains("Choices: a b a;b (Pair)\n"));
    CHECK(text->contains("Choices: a b a,b a;b (Pair)\n"));
    CHECK(text->contains("(split on \";\")\n    Choices: a b a,b (Pair)\n"));
    parse_test::inspect<args>({"app", "--audio=a,b", "--alternate=a,b", "a,b"}, [](const auto &result) {
        CHECK(result.audio == std::vector{codec::a, codec::b});
        CHECK(result.alternate == std::vector{codec::pair});
        CHECK(result.preview == std::vector{codec::pair});
    });
    constexpr clap::default_help plain{.options = {.show_properties = false}};
    constexpr clap::help_schema schema{^^args};
    CHECK(plain.field_details(schema.fields().front()) == "    Choices: a b a;b (Pair)");

    constexpr clap::settings whole{.split_after_separator = false};
    STATIC_REQUIRE(schema.split_after_separator);
    STATIC_REQUIRE_FALSE(clap::help_schema{^^args, whole}.split_after_separator);
    const auto separated = parse_test::help<args, whole, help>({"app", "--help"});
    REQUIRE(separated);
    CHECK(separated->contains("Choices: a b a;b (Pair)\n"));
    CHECK(separated->contains("(split on \";\" before --)\n    Choices: a b a,b a;b (after -- only) (Pair)\n"));
    parse_test::inspect<args, whole>({"app", "a;b", "--", "a;b"}, [](const auto &result) {
        CHECK(result.preview == std::vector{codec::a, codec::b, codec::pair});
    });

    struct copy {
        [[= clap::delimiter(";")]] std::vector<std::string> sources;
        [[= clap::long_arg]] std::optional<codec> audio;
        codec destination;
    };
    const auto suffix = parse_test::help<copy, clap::settings{}, help>({"app", "--help"});
    REQUIRE(suffix);
    CHECK(suffix->contains("DESTINATION (required)\n    Choices: a b a,b (Pair)\n"));
    CHECK(suffix->contains("Choices: a b a,b a;b (Pair)\n"));
    const auto after = parse_test::help<copy, whole, help>({"app", "--help"});
    REQUIRE(after);
    CHECK(after->contains("DESTINATION (required)\n    Choices: a b a,b a;b (after -- only) (Pair)\n"));
    parse_test::inspect<copy, whole>({"app", "--", "a;b"}, [](const auto &result) {
        CHECK(result.sources.empty());
        CHECK(result.destination == codec::pair);
    });
}

TEST_CASE("enum flags expand in place in help and only consuming aliases get a label", "[parse][help][enum]") {
    enum class format : std::uint8_t {
        pdf,
        html[[= clap::enum_name("web")]]
    };
    struct args {
        [[
            = clap::long_arg, = clap::enum_flags, = clap::short_arg('p', format::pdf),
            = clap::value_name("FORMAT")
        ]] format output;
    };
    constexpr clap::default_help detailed{.options = {.usage = clap::usage::detailed}};
    const auto text = parse_test::help<args, clap::settings{}, detailed>({"app", "--help"});
    REQUIRE(text);
    CHECK(text->contains("(--output FORMAT | --pdf | --web | -p)"));
    CHECK(text->contains("--output FORMAT, --pdf, --web, -p"));
    CHECK(text->contains("Choices: pdf web"));
    struct flags {
        [[= clap::enum_flags]] format output;
    };
    const auto flags_only = parse_test::help<flags>({"app", "--help"});
    REQUIRE(flags_only);
    CHECK(flags_only->contains("--pdf, --web"));
    CHECK_FALSE(flags_only->contains("Choices:"));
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

TEST_CASE("hidden help sections retain option parsing and help requests in child scopes", "[parse][help]") {
    struct[[= clap::command_name("run")]] Run {
        [[= clap::long_arg("count")]] int count;
        std::string input;
    };
    struct[[= clap::command_name("app")]] Args {
        [[= clap::subcommand]] std::variant<Run> command;
    };
    constexpr clap::default_help help{.options = {.options = {.show = false}, .show_arguments = false}};
    const auto root = parse_test::help<Args, clap::settings{}, help>({"app", "--help"});
    REQUIRE(root);
    CHECK(root->starts_with("Usage: app [-h] COMMAND\n\nCommands:\n"));
    CHECK_FALSE(root->contains("Options:"));
    CHECK_FALSE(root->contains("Arguments:"));
    CHECK(root->contains("  run\n"));

    const auto child = parse_test::help<Args, clap::settings{}, help>({"app", "run", "--help"});
    const auto target = parse_test::help<Args, clap::settings{}, help>({"app", "help", "run"});
    REQUIRE(child);
    REQUIRE(target);
    CHECK(*child == "Usage: app run --count COUNT [-h] INPUT\n");
    CHECK(*target == *child);

    parse_test::argv_input input{"app", "run", "--count", "7", "file"};
    const auto result = clap::parse<Args, clap::settings{}, help>(input.argc(), input.argv());
    REQUIRE(result);
    REQUIRE(std::holds_alternative<Args>(*result));
    const auto &run = std::get<Run>(std::get<Args>(*result).command);
    CHECK(run.count == 7);
    CHECK(run.input == "file");

    parse_test::argv_input missing{"app", "run", "file"};
    const auto error = clap::parse<Args, clap::settings{}, help>(missing.argc(), missing.argv());
    REQUIRE_FALSE(error);
    CHECK(error.error().code() == clap::parse_errc::missing_required_argument);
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
