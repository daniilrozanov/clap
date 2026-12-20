#include <clap/help.h>

#include <catch2/catch_test_macros.hpp>

#include <clap/annotations.h>
#include <clap/detail/schema.h>
#include <clap/detail/utils.h>
#include <clap/settings.h>

#include <cstddef>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace {

TEST_CASE("help categories preserve ordering aliases and standard builtins", "[help][headings]") {
    struct[[ = clap::help_heading("Remote:"), = clap::command_name("fetch"), = clap::command_name("f") ]] fetch {};
    struct status {};
    struct[[= clap::help_heading("Local:")]] save {};
    struct[[= clap::help_heading("Remote:")]] push {};
    struct args {
        [[= clap::help_heading("Inputs:")]] int first;
        int standard;
        [[= clap::help_heading("Other:")]] int second;
        [[= clap::help_heading("Inputs:")]] int third;
        [[ = clap::long_arg, = clap::short_arg('a'), = clap::help_heading("Network:") ]] bool alpha;
        [[= clap::short_arg('s')]] bool plain;
        [[ = clap::short_arg('b'), = clap::help_heading("Misc:") ]] bool beta;
        [[ = clap::short_arg('c'), = clap::help_heading("Network:") ]] bool gamma;
        [[ = clap::subcommand, = clap::help_heading("Inputs:") ]] std::variant<fetch, status, save, push> command;
    };
    constexpr clap::help_schema schema{^^args,
                                       {
                                           .version = "1"}};
    constexpr clap::default_help formatter{.options = {.width = 0, .show_properties = false}};
    CHECK(formatter.arguments_section(schema) ==
          "Arguments:\n  STANDARD\n\nInputs:\n  FIRST\n  THIRD\n  COMMAND\n\nOther:\n  SECOND\n");
    CHECK(formatter.options_section(schema) ==
          "Options:\n  -s\n  -h, --help     Show help\n      --version  Show version\n"
          "\nNetwork:\n  --alpha, -a\n  -c\n\nMisc:\n  -b\n");
    CHECK(formatter.commands_section(schema) ==
          "Commands:\n  status\n  help [COMMAND...]  Show help for this command or a subcommand\n"
          "\nRemote:\n  fetch, f\n  push\n\nLocal:\n  save\n");
    constexpr auto generated = clap::detail::static_text{formatter(schema, "app")};
    CHECK(formatter(schema, "app") == generated.view());
    auto hidden = formatter;
    hidden.options.show_arguments = false;
    hidden.options.options.show = false;
    CHECK(hidden.arguments_section(schema).empty());
    CHECK(hidden.options_section(schema).empty());
    CHECK(hidden.commands_section(schema) == formatter.commands_section(schema));
}

TEST_CASE("help category identity preserves empty and full byte headings", "[help][headings]") {
    struct empty {};
    struct args {
        [[ = clap::flatten, = clap::help_heading("Unused") ]] empty bundle;
        [[= clap::short_arg('a')]] bool standard;
        [[ = clap::short_arg('b'), = clap::help_heading("Options:") ]] bool same_title;
        [[ = clap::short_arg('c'), = clap::help_heading("") ]] bool empty_title;
        [[ = clap::short_arg('d'), = clap::help_heading(" A\nB\0C ") ]] bool bytes;
    };
    constexpr clap::help_schema schema{^^args,
                                       {
                                           .help = false}};
    clap::default_help formatter{.options = {.width = 0, .show_properties = false}};
    const std::string expected =
        std::string{"Options:\n  -a\n\nOptions:\n  -b\n\n\n  -c\n\n A\nB"} + '\0' + "C \n  -d\n";
    CHECK(formatter.options_section(schema) == expected);
    formatter.options.options.title = "Flags";
    CHECK(formatter.options_section(schema) == "Flags\n" + expected.substr(9));
    formatter.options.options.title = std::nullopt;
    CHECK(formatter.options_section(schema) == expected.substr(9));
    formatter.options.options.title = "";
    CHECK(formatter.options_section(schema) == "\n" + expected.substr(9));
    formatter.options.options.show = false;
    CHECK(formatter.options_section(schema).empty());
    formatter.options.show_arguments = false;
    CHECK(formatter.arguments_section(schema).empty());
}

TEST_CASE("help categories align and wrap independently", "[help][headings]") {
    struct[[ = clap::help_heading("Short"), = clap::description("one two three four") ]] x {};
    struct[[ = clap::help_heading("Long"), = clap::description("one two three four") ]] longer {};
    struct args {
        [[ = clap::short_arg('x'), = clap::help_heading("Short"),
           = clap::description("one two three four") ]] bool short_option;
        [[ = clap::long_arg("longer"), = clap::help_heading("Long"),
           = clap::description("one two three four") ]] bool long_option;
        [[= clap::subcommand]] std::variant<x, longer> command;
    };
    constexpr clap::help_schema schema{^^args,
                                       {
                                           .help = false}};
    constexpr clap::default_help formatter{.options = {.width = 22, .show_properties = false}};
    CHECK(formatter.options_section(schema) == "Short\n  -x  one two three\n      four\n\nLong\n      --longer  one\n  "
                                               "              two\n                three\n                four\n");
    CHECK(formatter.commands_section(schema) ==
          "Short\n  x  one two three\n     four\n\nLong\n  longer  one two\n          three four\n");
}

struct grouped_hooks : clap::default_help {
    constexpr clap::help_item field(const clap::help_schema &, const clap::help_field &) const {
        return {"field", "entry"};
    }
    constexpr clap::help_item builtin(std::span<const clap::help_binding>, std::string_view) const {
        return {"builtin", "entry"};
    }
    constexpr clap::help_item command_entry(const clap::help_schema &) const { return {"command", "entry"}; }
    constexpr std::string items(std::span<const clap::help_item> entries) const {
        std::string result;
        for (const auto &entry : entries)
            result += entry.names + "/" + entry.description + "\n";
        return result;
    }
    constexpr std::string section(std::string_view title, std::string_view entries) const {
        return entries.empty() ? "" : "<" + std::string(title) + ">\n" + std::string(entries);
    }
};

TEST_CASE("grouped sections dispatch concrete entry list and section hooks", "[help][headings]") {
    struct[[= clap::help_heading("Children")]] child {};
    struct args {
        [[ = clap::long_arg, = clap::help_heading("Named") ]] bool flag;
        [[ = clap::subcommand, = clap::help_heading("Choice") ]] std::variant<child> command;
    };
    constexpr clap::help_schema schema{^^args};
    constexpr grouped_hooks formatter{};
    CHECK(formatter.arguments_section(schema) == "<Choice>\n  field entry\n");
    CHECK(formatter.options_section(schema) == "<Options:>\nbuiltin/entry\n\n<Named>\nfield/entry\n");
    CHECK(formatter.commands_section(schema) ==
          "<Commands:>\nhelp [COMMAND...]/Show help for this command or a subcommand\n\n<Children>\ncommand/entry\n");
    struct sections : grouped_hooks {
        constexpr std::string options_section(const clap::help_schema &) const { return "options override"; }
        constexpr std::string arguments_section(const clap::help_schema &) const { return "arguments override"; }
        constexpr std::string commands_section(const clap::help_schema &) const { return "commands override"; }
    };
    CHECK(sections{}(schema, "app").ends_with("arguments override\n\noptions override\n\ncommands override\n"));
}

enum class format {
    json[[ = clap::enum_name("json"), = clap::enum_name("j"), = clap::description("JSON output") ]],
    text[[= clap::description("Text output")]]
};

int initialized;

std::string_view output_default() {
    ++initialized;
    return "private-runtime-default";
}

struct[[ = clap::command_name("copy"), = clap::description("Copy inputs") ]] arguments {
    [[ = clap::min_items(2), = clap::value_name("SOURCE"),
       = clap::description("Input files") ]] std::vector<std::string>
        sources;

    [[ = clap::value_name("DEST"), = clap::description("Destination") ]] std::string destination;

    [[
        = clap::short_arg('o'), = clap::long_arg("output"), = clap::value_name("PATH"),
        = clap::description("Destination override")
    ]] std::string_view output = output_default();

    [[ = clap::long_arg("format"), = clap::long_arg("json", format::json),
       = clap::value_name("FORMAT") ]] format style = format::text;

    [[= clap::long_arg("verbose")]] bool verbose = false;
};

constexpr clap::settings options{
    .negative_names = true,
    .help_names = {clap::short_arg('H'), clap::long_arg("assist")},
    .version = "copy 1.0",
};

constexpr auto &command = clap::detail::command_schema<arguments, options>;
constexpr auto generated = clap::detail::static_text{clap::default_help{}(command, "copy")};

constexpr std::string_view expected = "Usage: copy [-o PATH] [--format FORMAT] [--verbose] [-H] [--version] SOURCE...\n"
                                      "            DEST\n"
                                      "\nCopy inputs\n"
                                      "\nArguments:\n"
                                      "  SOURCE... (required) (repeatable) (minimum 2 items)  Input files\n"
                                      "  DEST (required)  Destination\n"
                                      "\nOptions:\n"
                                      "  -o, --output PATH            (optional)  Destination override\n"
                                      "      --format FORMAT, --json  (optional)\n"
                                      "                                   Choices: json j (JSON output) text (Text\n"
                                      "                               output)\n"
                                      "      --verbose, --no-verbose  (optional)\n"
                                      "  -H, --assist                 Show help\n"
                                      "      --version                Show version\n";

static_assert(generated.view() == expected, generated.view());

struct annotated_help : clap::default_help {
    constexpr std::string header(const clap::help_schema &, std::string_view path) const {
        return "Manual for " + std::string(path);
    }

    constexpr std::string usage(const clap::help_schema &schema, std::string_view path) const {
        return "Invocation: " + clap::default_help::usage(schema, path).substr(7);
    }

    constexpr std::string description(const clap::help_schema &schema) const {
        return "About: " + clap::default_help::description(schema);
    }

    constexpr std::string field_usage(const clap::help_schema &schema, const clap::help_field &field) const {
        if (field.identifier.view() == "destination")
            return "TARGET";
        return clap::default_help::field_usage(schema, field);
    }

    constexpr clap::help_item field(const clap::help_schema &schema, const clap::help_field &field) const {
        auto item = clap::default_help::field(schema, field);
        if (field.identifier.view() == "output")
            item.description += "\nUse '-' for standard output.";
        return item;
    }

    constexpr std::string section(std::string_view title, std::string_view entries) const {
        return clap::default_help::section(title == "Options:" ? "Flags:" : title, entries);
    }

    constexpr std::string footer(const clap::help_schema &schema, std::string_view) const {
        return "End of " + std::string(schema.names().front().view()) + " manual";
    }
};

constexpr auto annotated = clap::detail::static_text{annotated_help{}(command, "copy")};
static_assert(annotated.view().starts_with("Manual for copy\n\nInvocation: copy [-o PATH] "));
static_assert(annotated.view().contains(" SOURCE...\n            TARGET\n"));
static_assert(annotated.view().contains("  TARGET (required)  Destination\n"));
static_assert(annotated.view().contains("Use '-' for standard output."));
static_assert(annotated.view().contains("\nFlags:\n"));

struct[[ = clap::command_name("build"), = clap::command_name("b"), = clap::description("Build target") ]] build {};

struct root {
    [[= clap::subcommand]] std::variant<std::monostate, build> command;
};

struct command_help : clap::default_help {
    constexpr clap::help_item command_entry(const clap::help_schema &schema) const {
        auto item = clap::default_help::command_entry(schema);
        item.names += " [BUILD_TARGET]";
        item.description += "\nConsult the build manual.";
        return item;
    }

    constexpr clap::help_item builtin(std::span<const clap::help_binding> bindings,
                                      std::string_view description) const {
        return clap::default_help::builtin(bindings, "Built-in: " + std::string(description));
    }
};

struct usage_arguments {
    std::string input;
    [[ = clap::short_arg('a'), = clap::long_arg("all") ]] bool all;
    [[ = clap::short_arg('q'), = clap::long_arg("quiet") ]] bool quiet;
    [[= clap::short_arg('x')]] bool x;
    [[= clap::short_arg('z')]] bool z;
    [[= clap::long_arg("only")]] bool only;
    [[ = clap::long_arg("output"), = clap::short_arg('o'), = clap::value_name("FILE") ]] std::string output;
    [[ = clap::short_arg('c'), = clap::long_arg("config"), = clap::value_name("FILE") ]] std::string config;
};

} // namespace

TEST_CASE("default help renders schema metadata at compile time and runtime", "[help]") {
    initialized = 0;
    const auto text = clap::default_help{}(command, "copy");
    CHECK(text == expected);
    CHECK(text == generated.view());
    CHECK(initialized == 0);

    std::string path = "runtime copy";
    CHECK(clap::default_help{}(command, path).starts_with("Usage: runtime copy [-o PATH] "));
}

TEST_CASE("default help composes overridden steps without losing defaults", "[help]") {
    const auto text = annotated_help{}(command, "copy");
    CHECK(text == annotated.view());
    CHECK(text.starts_with("Manual for copy\n\nInvocation: copy [-o PATH] "));
    CHECK(text.contains(" SOURCE...\n            TARGET\n"));
    CHECK(text.contains("\nAbout: Copy inputs\n"));
    CHECK(text.contains("\nArguments:\n  SOURCE... (required) (repeatable) (minimum 2 items)"));
    CHECK(text.contains("  TARGET (required)  Destination\n"));
    CHECK(text.contains("\nFlags:\n  -o, --output PATH            (optional)  Destination override\n"
                        "                               Use '-' for standard output.\n"));
    CHECK(text.contains("Choices: json j (JSON output) text (Text\n"
                        "                               output)"));
    CHECK(text.ends_with("\nEnd of copy manual\n"));
}

TEST_CASE("default help composes overridden command and builtin entries", "[help]") {
    constexpr auto &schema = clap::detail::command_schema<root, clap::settings{}>;
    constexpr auto compiled = clap::detail::static_text{command_help{}(schema, "root")};
    const auto text = command_help{}(schema, "root");
    CHECK(text == compiled.view());
    CHECK(text.contains("\nOptions:\n  -h, --help  Built-in: Show help\n"));
    CHECK(command_help{}.commands_section(schema) ==
          "Commands:\n"
          "  build, b [BUILD_TARGET]  Build target\n"
          "                           Consult the build manual.\n"
          "  help [COMMAND...]        Show help for this command or a subcommand\n");
}

TEST_CASE("command lists align aliases and wrap descriptions within the total width", "[help][layout]") {
    struct silent {};
    struct args {
        [[= clap::subcommand]] std::variant<build, silent> command;
    };
    constexpr auto &schema = clap::detail::command_schema<args, clap::settings{.help = false}>;
    constexpr clap::default_help help{.options = {.width = 20}};
    constexpr auto compiled = clap::detail::static_text{help.commands_section(schema)};
    CHECK(help.commands_section(schema) == "Commands:\n"
                                           "  build, b  Build\n"
                                           "            target\n"
                                           "  silent\n");
    CHECK(help.commands_section(schema) == compiled.view());
    CHECK(clap::default_help{.options = {.width = 0}}.commands_section(schema) ==
          "Commands:\n  build, b  Build target\n  silent\n");

    constexpr auto &with_builtin = clap::detail::command_schema<root, clap::settings{}>;
    CHECK(clap::default_help{.options = {.width = 10}}.commands_section(with_builtin) == "Commands:\n"
                                                                                         "  build, b\n"
                                                                                         "    Build\n"
                                                                                         "    target\n"
                                                                                         "  help\n"
                                                                                         "  [COMMAND\n"
                                                                                         "  ...]\n"
                                                                                         "    Show\n"
                                                                                         "    help\n"
                                                                                         "    for\n"
                                                                                         "    this\n"
                                                                                         "    comman\n"
                                                                                         "    d or a\n"
                                                                                         "    subcom\n"
                                                                                         "    mand\n");
}

TEST_CASE("help text blocks preserve content and omit empty sections", "[help]") {
    struct empty {};
    constexpr auto &schema = clap::detail::command_schema<empty, clap::settings{.help = false}>;
    CHECK(clap::default_help{}(schema, "empty") == "Usage: empty\n");

    constexpr clap::default_help configured{
        .options =
            {
                .header = {std::string_view{"Header\0note", 11}},
                .footer = {"First line\nSecond line\n"},
            },
    };
    constexpr auto compiled = clap::detail::static_text{configured(schema, "empty")};
    const auto text = configured(schema, "empty");
    const auto wanted = std::string("Header\0note", 11) + "\n\nUsage: empty\n\nFirst line\nSecond line\n";
    CHECK(text == wanted);
    CHECK(text == compiled.view());
}

TEST_CASE("help section visibility omits complete blocks independently", "[help]") {
    constexpr auto arguments_begin = expected.find("\nArguments:");
    constexpr auto options_begin = expected.find("\nOptions:");

    SECTION("hide options") {
        constexpr clap::default_help help{.options = {.options = {.show = false}}};
        constexpr auto compiled = clap::detail::static_text{help(command, "copy")};
        CHECK(help(command, "copy") == expected.substr(0, options_begin));
        CHECK(help(command, "copy") == compiled.view());
        CHECK(help.options_section(command).empty());
    }

    SECTION("hide arguments") {
        constexpr clap::default_help help{.options = {.show_arguments = false}};
        constexpr auto compiled = clap::detail::static_text{help(command, "copy")};
        CHECK(help(command, "copy") ==
              std::string(expected.substr(0, arguments_begin)) + std::string(expected.substr(options_begin)));
        CHECK(help(command, "copy") == compiled.view());
        CHECK(help.arguments_section(command).empty());
    }

    SECTION("hide both while retaining surrounding blocks and commands") {
        constexpr clap::default_help help{
            .options =
                {
                    .header = {"Header"},
                    .footer = {"Footer"},
                    .options = {.show = false},
                    .show_arguments = false,
                },
        };
        constexpr auto compiled = clap::detail::static_text{help(command, "copy")};
        CHECK(help(command, "copy") == "Header\n\n" + std::string(expected.substr(0, arguments_begin)) + "\nFooter\n");
        CHECK(help(command, "copy") == compiled.view());

        constexpr auto &schema = clap::detail::command_schema<root, clap::settings{}>;
        CHECK(help(schema, "root") == "Header\n\nUsage: root [-h] [COMMAND]\n"
                                      "\nCommands:\n"
                                      "  build, b           Build target\n"
                                      "  help [COMMAND...]  Show help for this command or a subcommand\n"
                                      "\nFooter\n");
    }
}

TEST_CASE("options titles distinguish omitted empty and custom heading lines", "[help]") {
    constexpr auto title_begin = expected.find("Options:\n");
    constexpr auto entries = expected.substr(title_begin + std::string_view{"Options:\n"}.size());
    struct example {
        clap::options::options options;
        std::string_view heading;
    };
    constexpr example examples[]{
        {.options = {.title = "Flags"}, .heading = "Flags\n"},
        {.options = {.title = std::nullopt}, .heading = ""},
        {.options = {.title = ""}, .heading = "\n"},
        {.options = {.title = "Flags\0note:"}, .heading = std::string_view{"Flags\0note:\n", 12}},
    };
    constexpr bool compiled = [&] {
        for (const auto &example : examples) {
            const clap::default_help help{.options = {.options = example.options}};
            if (help.options_section(command) != std::string(example.heading) + std::string(entries))
                return false;
        }
        return true;
    }();
    CHECK(compiled);

    struct empty {};
    constexpr auto &empty_schema = clap::detail::command_schema<empty, clap::settings{.help = false}>;
    for (const auto &example : examples) {
        INFO(example.heading);
        clap::default_help help{.options = {.options = example.options}};
        const auto section = std::string(example.heading) + std::string(entries);
        CHECK(help.options_section(command) == section);
        CHECK(help(command, "copy") == std::string(expected.substr(0, title_begin)) + section);
        CHECK(help.options_section(empty_schema).empty());
        help.options.options.show = false;
        CHECK(help.options_section(command).empty());
    }

    clap::default_help help;
    help.options.options.title = std::nullopt;
    CHECK(help.options_section(command) == entries);
}

TEST_CASE("hidden help properties retain descriptions choices and usage", "[help]") {
    constexpr clap::default_help help{.options = {.show_properties = false}};
    constexpr auto compiled = clap::detail::static_text{help(command, "copy")};
    const auto text = help(command, "copy");
    CHECK(text == compiled.view());
    CHECK(text.starts_with(clap::default_help{}.usage(command, "copy")));
    CHECK(text.contains("\nArguments:\n  SOURCE... Input files\n  DEST Destination\n"));
    CHECK(text.contains("\nOptions:\n  -o, --output PATH            Destination override\n"));
    CHECK(text.contains("--format FORMAT, --json"));
    CHECK(text.contains("Choices: json j (JSON output) text (Text\n"
                        "                               output)"));
    CHECK(text.contains("\n      --verbose, --no-verbose\n"));
    CHECK(text.contains("Show help"));
    CHECK(text.contains("Show version"));
    const std::string_view properties[]{"(required)", "(optional)", "(repeatable)", "(minimum"};
    for (const auto property : properties)
        CHECK_FALSE(text.contains(property));

    struct forwarded {
        [[ = clap::short_arg('v'), = clap::count, = clap::description("Be verbose") ]] unsigned verbose;
        [[ = clap::long_arg("include"), = clap::description("Search directories") ]] std::vector<std::string> include;
        std::string executable;
        [[ = clap::remainder, = clap::description("Child arguments") ]] std::vector<std::string> arguments;
    };
    constexpr auto &schema = clap::detail::command_schema<forwarded, clap::settings{}>;
    const auto marked = clap::default_help{}(schema, "forward");
    const auto plain = help(schema, "forward");
    const std::string_view tail_properties[]{"(required)", "(optional)", "(counter)", "(repeatable)", "(raw tail)"};
    for (const auto property : tail_properties) {
        CHECK(marked.contains(property));
        CHECK_FALSE(plain.contains(property));
    }
    CHECK(plain.contains("\nArguments:\n  EXECUTABLE\n  [ARGUMENTS...] Child arguments\n"));
    CHECK(plain.contains("Be verbose"));
    CHECK(plain.contains("Search directories"));
}

TEST_CASE("option items align descriptions and wrap within the total width", "[help][layout]") {
    const auto render = [] {
        const clap::help_item entries[]{
            {.names = "-a", .description = "Alpha beta gamma"},
            {.names = "--long", .description = "Long value"},
            {.names = "--empty", .description = ""},
        };
        return clap::default_help{.options = {.width = 24}}.items(entries);
    };
    constexpr auto compiled = clap::detail::static_text{render()};
    CHECK(render() == "  -a       Alpha beta\n"
                      "           gamma\n"
                      "  --long   Long value\n"
                      "  --empty\n");
    CHECK(render() == compiled.view());
    CHECK(clap::default_help{}.items({}).empty());
}

TEST_CASE("option layout measures customized names and builtins after rendering", "[help][layout]") {
    struct args {
        [[= clap::short_arg('a')]] bool all;
    };
    struct custom_help : clap::default_help {
        constexpr std::string option_spelling(const clap::help_binding &, const clap::help_field &) const {
            return "argument";
        }
        constexpr std::string field_details(const clap::help_field &) const { return "Custom details"; }
        constexpr clap::help_item builtin(std::span<const clap::help_binding>, std::string_view description) const {
            return {.names = "documentation", .description = std::string(description)};
        }
    };
    constexpr auto &schema = clap::detail::command_schema<args, clap::settings{}>;
    constexpr auto compiled = clap::detail::static_text{custom_help{}.options_section(schema)};
    CHECK(custom_help{}.options_section(schema) == "Options:\n"
                                                   "  argument       Custom details\n"
                                                   "  documentation  Show help\n");
    CHECK(custom_help{}.options_section(schema) == compiled.view());
}

TEST_CASE("option items preserve explicit lines and measure the longest name line", "[help][layout]") {
    const clap::help_item entries[]{
        {.names = "-a\n--all", .description = "First\n\nLast"},
        {.names = "", .description = "Only description"},
        {.names = "", .description = ""},
    };
    clap::default_help help{.options = {.width = 0}};
    CHECK(help.items(entries) == "  -a     First\n"
                                 "  --all\n"
                                 "         Last\n"
                                 "         Only description\n");
    help.options.width = 25;
    CHECK(help.items(entries).ends_with("         Only description\n"));
    help.options.width = 24;
    CHECK(help.items(entries).ends_with("         Only\n"
                                        "         description\n"));
}

TEST_CASE("narrow option lists stack entries and split overlong words", "[help][layout]") {
    const clap::help_item entries[]{
        {.names = "--long-option", .description = "Alpha beta gamma"},
    };
    CHECK(clap::default_help{.options = {.width = 12}}.items(entries) == "  --long-opt\n"
                                                                         "  ion\n"
                                                                         "    Alpha\n"
                                                                         "    beta\n"
                                                                         "    gamma\n");

    const std::size_t widths[]{1, 2, 3, 4, 5, 12, 17, 18, 24, 80};
    for (const auto width : widths) {
        INFO(width);
        const auto text = clap::default_help{.options = {.width = width}}.items(entries);
        for (const auto line : text | std::views::split('\n'))
            CHECK(std::string_view(line).size() <= width);
        auto content = text;
        std::erase_if(content, [](char ch) { return ch == ' ' || ch == '\n'; });
        CHECK(content == "--long-optionAlphabetagamma");
    }
}

TEST_CASE("option width counts bytes and preserves embedded nulls", "[help][layout]") {
    const clap::help_item entries[]{
        {.names = "-x", .description = std::string("ab\0cd", 5)},
        {.names = "-y", .description = "\xc3\xa9\xc3\xa9"},
    };
    const auto text = clap::default_help{.options = {.width = 9}}.items(entries);
    constexpr char expected[] = "  -x  ab\0\n      cd\n  -y  \xc3\xa9\xc3\n      \xa9\n";
    CHECK(text == std::string_view(expected, sizeof(expected) - 1));
}

TEST_CASE("detail aliases share labels and select long value separators", "[help]") {
    struct args {
        [[ = clap::short_arg('o'), = clap::long_arg("output"), = clap::value_name("FILE") ]] std::string output;
        [[ = clap::long_arg("destination"), = clap::short_arg('d'),
           = clap::value_name("DEST") ]] std::string destination;
        [[ = clap::short_arg('a'), = clap::short_arg('b'), = clap::value_name("N") ]] int number;
        [[
            = clap::short_arg('f', 1), = clap::long_arg("format"), = clap::long_arg("style"),
            = clap::long_arg("json", 1), = clap::value_name("N")
        ]] int format;
        [[ = clap::long_arg("path"), = clap::value_name("PATH") ]] std::string path;
        [[= clap::long_arg("verbose")]] bool verbose;
    };
    constexpr auto &schema = clap::detail::command_schema<args, clap::settings{}>;
    struct example {
        clap::options::value_separator separator;
        std::string_view names[6];
    };
    constexpr example examples[]{
        {.separator = clap::options::value_separator::space,
         .names = {"-o, --output FILE", "--destination, -d DEST", "-a, -b N", "-f, --format, --style N, --json",
                   "    --path PATH", "    --verbose"}},
        {.separator = clap::options::value_separator::equals,
         .names = {"-o, --output=FILE", "--destination, -d DEST", "-a, -b N", "-f, --format, --style=N, --json",
                   "    --path=PATH", "    --verbose"}},
    };
    constexpr bool compiled = [&] {
        for (const auto &example : examples) {
            const clap::default_help help{.options = {.options = {.long_value_separator = example.separator}}};
            for (const auto i : std::views::indices(schema.fields().size()))
                if (help.field(schema, schema.fields()[i]).names != example.names[i])
                    return false;
        }
        return true;
    }();
    CHECK(compiled);
    for (const auto &example : examples) {
        const clap::default_help help{
            .options = {.usage = clap::usage::detailed, .options = {.long_value_separator = example.separator}},
        };
        for (const auto i : std::views::indices(schema.fields().size())) {
            INFO(example.names[i]);
            CHECK(help.field(schema, schema.fields()[i]).names == example.names[i]);
        }
        CHECK(help.field_usage(schema, schema.fields().front()) == "(-o FILE | --output FILE)");
    }

    struct renamed_help : clap::default_help {
        constexpr std::string option_spelling(const clap::help_binding &binding, const clap::help_field &field) const {
            return "@" + clap::default_help::option_spelling(binding, field);
        }
    };
    CHECK(renamed_help{}.field(schema, schema.fields().front()).names == "@-o, @--output FILE");
    CHECK(renamed_help{}.field_usage(schema, schema.fields().front()) == "@-o FILE");
}

TEST_CASE("long-only options and builtins reserve the short alias column", "[help][layout]") {
    struct args {
        [[ = clap::short_arg('v'), = clap::long_arg("verbose"), = clap::description("Be verbose") ]] bool verbose;
        [[ = clap::long_arg("dry-run"), = clap::description("Preview changes") ]] bool dry_run;
    };
    constexpr clap::settings settings{.help_names = {clap::long_arg("help")}, .version = "1.0"};
    constexpr auto &schema = clap::detail::command_schema<args, settings>;
    constexpr clap::default_help help{.options = {.show_properties = false}};
    constexpr auto compiled = clap::detail::static_text{help.options_section(schema)};
    CHECK(help.options_section(schema) == "Options:\n"
                                          "  -v, --verbose  Be verbose\n"
                                          "      --dry-run  Preview changes\n"
                                          "      --help     Show help\n"
                                          "      --version  Show version\n");
    CHECK(help.options_section(schema) == compiled.view());
}

TEST_CASE("usage wraps rendered entries within the total width", "[help][usage][layout]") {
    struct args {
        [[= clap::short_arg('C')]] bool compress;
        [[= clap::short_arg('4')]] bool ipv4;
        [[= clap::short_arg('A')]] bool forward_agent;
        [[ = clap::short_arg('v'), = clap::count ]] unsigned verbose;
        [[ = clap::short_arg('b'), = clap::value_name("bind_address") ]] std::optional<std::string> bind_address;
        [[ = clap::short_arg('p'), = clap::value_name("port") ]] std::optional<unsigned> port;
        [[= clap::value_name("destination")]] std::string destination;
        [[ = clap::remainder, = clap::value_name("command") ]] std::vector<std::string> command;
    };
    constexpr clap::settings settings{.help_names = {clap::long_arg("help")}};
    constexpr auto &schema = clap::detail::command_schema<args, settings>;
    constexpr clap::default_help help{.options = {.usage = clap::usage::compact, .width = 40}};
    constexpr auto compiled = clap::detail::static_text{help.usage(schema, "ssh")};
    CHECK(help.usage(schema, "ssh") == "Usage: ssh [-4ACv] [-b bind_address]\n"
                                       "           [-p port] [--help]\n"
                                       "           destination [command...]\n");
    CHECK(help.usage(schema, "ssh") == compiled.view());

    constexpr clap::default_help unlimited{.options = {.usage = clap::usage::compact, .width = 0}};
    CHECK(unlimited.usage(schema, "ssh") ==
          "Usage: ssh [-4ACv] [-b bind_address] [-p port] [--help] destination [command...]\n");

    const std::size_t widths[]{1, 2, 7, 10, 11, 12, 20, 40, 80};
    const std::string_view paths[]{"ssh", "very-long-command-path nested"};
    for (const auto path : paths) {
        auto expected = unlimited.usage(schema, path);
        std::erase_if(expected, [](char ch) { return ch == ' ' || ch == '\n'; });
        for (const auto width : widths) {
            INFO(path);
            INFO(width);
            auto text =
                clap::default_help{.options = {.usage = clap::usage::compact, .width = width}}.usage(schema, path);
            for (const auto line : text | std::views::split('\n'))
                CHECK(std::string_view(line).size() <= width);
            std::erase_if(text, [](char ch) { return ch == ' ' || ch == '\n'; });
            CHECK(text == expected);
        }
    }
}

TEST_CASE("usage covers every mode and name selection at compile time and runtime", "[help][usage]") {
    constexpr auto &schema = clap::detail::command_schema<usage_arguments, clap::settings{.help = false}>;
    struct example {
        clap::usage::options options;
        std::string_view expected;
    };
    constexpr example examples[]{
        {.options = clap::usage::minimal, .expected = "Usage: app [OPTIONS] --output FILE -c FILE INPUT\n"},
        {.options = {.mode = clap::usage::mode::summary, .names = clap::usage::names::prefer_short},
         .expected = "Usage: app [OPTIONS] -o FILE -c FILE INPUT\n"},
        {.options = {.mode = clap::usage::mode::summary, .names = clap::usage::names::prefer_long},
         .expected = "Usage: app [OPTIONS] --output FILE --config FILE INPUT\n"},
        {.options = {.mode = clap::usage::mode::summary, .names = clap::usage::names::all},
         .expected = "Usage: app [OPTIONS] (--output FILE | -o FILE) (-c FILE | --config FILE) INPUT\n"},
        {.options = {}, .expected = "Usage: app [-a] [-q] [-x] [-z] [--only] --output FILE -c FILE INPUT\n"},
        {.options = {.names = clap::usage::names::prefer_short},
         .expected = "Usage: app [-a] [-q] [-x] [-z] [--only] -o FILE -c FILE INPUT\n"},
        {.options = {.names = clap::usage::names::prefer_long},
         .expected = "Usage: app [--all] [--quiet] [-x] [-z] [--only] --output FILE --config FILE\n"
                     "           INPUT\n"},
        {.options = clap::usage::detailed,
         .expected = "Usage: app [-a | --all] [-q | --quiet] [-x] [-z] [--only]\n"
                     "           (--output FILE | -o FILE) (-c FILE | --config FILE) INPUT\n"},
        {.options = {.mode = clap::usage::mode::clustered},
         .expected = "Usage: app [-aqxz] [--only] --output FILE -c FILE INPUT\n"},
        {.options = clap::usage::compact, .expected = "Usage: app [-aqxz] [--only] -o FILE -c FILE INPUT\n"},
        {.options = {.mode = clap::usage::mode::clustered, .names = clap::usage::names::prefer_long},
         .expected = "Usage: app [-xz] [--all] [--quiet] [--only] --output FILE --config FILE INPUT\n"},
        {.options = {.mode = clap::usage::mode::clustered, .names = clap::usage::names::all},
         .expected = "Usage: app [-xz] [-a | --all] [-q | --quiet] [--only] "
                     "(--output FILE | -o FILE)\n"
                     "           (-c FILE | --config FILE) INPUT\n"},
    };
    constexpr bool compiled = [&] {
        for (const auto &example : examples) {
            const clap::default_help help{.options = {.usage = example.options}};
            if (help.usage(schema, "app") != example.expected)
                return false;
        }
        return true;
    }();
    CHECK(compiled);
    for (const auto &example : examples) {
        INFO(example.expected);
        const clap::default_help help{.options = {.usage = example.options}};
        CHECK(help.usage(schema, "app") == example.expected);
    }
}

TEST_CASE("usage preserves requiredness and each spelling's value consumption", "[help][usage]") {
    struct args {
        [[ = clap::short_arg('f', 1), = clap::long_arg("format"), = clap::value_name("N") ]] int format;
        [[ = clap::short_arg('c'), = clap::count ]] unsigned count;
        [[ = clap::short_arg('x', 1), = clap::long_arg("number"), = clap::value_name("N") ]] int number = 0;
        [[ = clap::short_arg('i'), = clap::long_arg("include"), = clap::value_name("DIR") ]] std::vector<std::string>
            include;
        [[ = clap::long_arg("color"), = clap::negative_names(true) ]] bool color;
        [[ = clap::short_arg('b'), = clap::short_arg('B') ]] bool mode;
    };
    constexpr auto &schema = clap::detail::command_schema<args, clap::settings{.help = false}>;
    constexpr clap::default_help minimal{.options = {.usage = clap::usage::minimal}};
    constexpr clap::default_help detailed{.options = {.usage = clap::usage::detailed}};
    clap::default_help compact{.options = {.usage = clap::usage::compact}};
    CHECK(minimal.usage(schema, "app") == "Usage: app [OPTIONS] -f\n");
    CHECK(detailed.usage(schema, "app") ==
          "Usage: app (-f | --format N) [-c] [-x | --number N] [-i DIR | --include DIR]...\n"
          "           [--color | --no-color] [-b | -B]\n");
    CHECK(compact.usage(schema, "app") == "Usage: app [-bcx] -f [-i DIR]... [--color]\n");
    compact.options.usage.names = clap::usage::names::prefer_long;
    CHECK(compact.usage(schema, "app") == "Usage: app [-bc] --format N [--number N] [--include DIR]... [--color]\n");
    compact.options.usage.names = clap::usage::names::all;
    CHECK(compact.usage(schema, "app") ==
          "Usage: app [-c] (-f | --format N) [-x | --number N] [-i DIR | --include DIR]...\n"
          "           [--color | --no-color] [-b | -B]\n");
    compact.options.usage.mode = clap::usage::mode::summary;
    CHECK(compact.usage(schema, "app") == "Usage: app [OPTIONS] (-f | --format N)\n");
}

TEST_CASE("usage summaries retain required options and verbatim positional labels", "[help][usage]") {
    struct args {
        [[= clap::value_name("[USER@]HOST:SRC")]] std::string source;
        [[ = clap::short_arg('o'), = clap::long_arg("output"), = clap::value_name("DEST") ]] std::string output;
        [[ = clap::remainder, = clap::value_name("ARG") ]] std::vector<std::string> tail;
    };
    constexpr auto &schema = clap::detail::command_schema<args, clap::settings{.help = false}>;
    clap::default_help help{.options = {.usage = clap::usage::minimal}};
    CHECK(help.usage(schema, "app") == "Usage: app -o DEST [USER@]HOST:SRC [ARG...]\n");
    help.options.usage.names = clap::usage::names::all;
    CHECK(help.usage(schema, "app") == "Usage: app (-o DEST | --output DEST) [USER@]HOST:SRC [ARG...]\n");

    constexpr auto &with_help = clap::detail::command_schema<args, clap::settings{}>;
    help.options.usage.placeholder = {"[OPTION]..."};
    CHECK(help.usage(with_help, "app") ==
          "Usage: app [OPTION]... (-o DEST | --output DEST) [USER@]HOST:SRC [ARG...]\n");
    help.options.usage.placeholder = {""};
    CHECK(help.usage(with_help, "app") == "Usage: app (-o DEST | --output DEST) [USER@]HOST:SRC [ARG...]\n");

    const clap::usage::mode expanded_modes[]{clap::usage::mode::expanded, clap::usage::mode::clustered};
    help.options.usage.placeholder = {"[OPTION]..."};
    for (const auto mode : expanded_modes) {
        help.options.usage.mode = mode;
        CHECK(help.usage(with_help, "app") ==
              "Usage: app (-o DEST | --output DEST) [-h | --help] [USER@]HOST:SRC [ARG...]\n");
    }

    struct empty {};
    constexpr auto &empty_schema = clap::detail::command_schema<empty, clap::settings{.help = false}>;
    const clap::usage::mode modes[]{clap::usage::mode::summary, clap::usage::mode::expanded,
                                    clap::usage::mode::clustered};
    for (const auto mode : modes) {
        help.options.usage.mode = mode;
        CHECK(help.usage(empty_schema, "app") == "Usage: app\n");
    }
}

TEST_CASE("usage modes describe command scopes and configured builtin names", "[help][usage]") {
    struct[[ = clap::command_name("run"), = clap::command_name("r") ]] Run {
        [[ = clap::short_arg('q'), = clap::long_arg("quiet") ]] bool quiet;
    };
    struct[[= clap::command_name("app")]] Root {
        [[ = clap::subcommand, = clap::value_name("COMMAND") ]] std::variant<Run> command;
        [[ = clap::short_arg('a'), = clap::long_arg("all") ]] bool all;
    };
    constexpr clap::settings settings{
        .help_names = {clap::long_arg("assist"), clap::short_arg('H')},
        .version = "1.0",
        .version_names = {clap::short_arg('V'), clap::long_arg("release")},
    };
    constexpr auto &root = clap::detail::command_schema<Root, settings>;
    constexpr auto &child = *root.commands().front().child;
    constexpr clap::default_help minimal{.options = {.usage = clap::usage::minimal}};
    constexpr clap::default_help detailed{.options = {.usage = clap::usage::detailed}};
    constexpr clap::default_help compact{.options = {.usage = clap::usage::compact}};
    CHECK(minimal.usage(root, "app") == "Usage: app [OPTIONS] COMMAND\n");
    CHECK(minimal.usage(child, "app run") == "Usage: app run [OPTIONS]\n");
    CHECK(detailed.usage(root, "app") == "Usage: app [-a | --all] [--assist | -H] [-V | --release] COMMAND\n");
    CHECK(detailed.usage(child, "app run") == "Usage: app run [-q | --quiet] [--assist | -H]\n");
    CHECK(compact.usage(root, "app") == "Usage: app [-HVa] COMMAND\n");
    CHECK(compact.usage(child, "app run") == "Usage: app run [-Hq]\n");
}

TEST_CASE("usage clusters sort punctuation digits letters and builtins lexicographically", "[help][usage]") {
    struct args {
        [[= clap::short_arg('z')]] bool last;
        [[= clap::short_arg('a')]] bool first;
        [[= clap::short_arg('9')]] bool digit;
        [[= clap::short_arg('!')]] bool punctuation;
        [[= clap::short_arg('A')]] bool upper;
    };
    constexpr clap::settings settings{
        .help_names = {clap::short_arg('H')},
        .version = "1.0",
        .version_names = {clap::short_arg('V')},
    };
    constexpr auto &schema = clap::detail::command_schema<args, settings>;
    constexpr clap::default_help help{.options = {.usage = clap::usage::compact}};
    constexpr auto compiled = clap::detail::static_text{help.usage(schema, "app")};
    CHECK(help.usage(schema, "app") == "Usage: app [-!9AHVaz]\n");
    CHECK(help.usage(schema, "app") == compiled.view());
}

TEST_CASE("usage customization honors field spelling and builtin overrides", "[help][usage]") {
    struct custom_help : clap::default_help {
        constexpr std::string field_usage(const clap::help_schema &schema, const clap::help_field &field) const {
            if (field.identifier.view() == "all")
                return "[ALL]";
            return clap::default_help::field_usage(schema, field);
        }
        constexpr std::string option_spelling(const clap::help_binding &binding, const clap::help_field &field) const {
            auto text = clap::default_help::option_spelling(binding, field);
            if (field.identifier.view() == "quiet")
                text += " (quiet)";
            return text;
        }
        constexpr std::string builtin_usage(std::span<const clap::help_binding> bindings) const {
            return clap::default_help::builtin_usage(bindings) + " (help)";
        }
    };
    constexpr auto &schema = clap::detail::command_schema<usage_arguments, clap::settings{}>;
    constexpr auto help = [] {
        custom_help result;
        result.options.usage = clap::usage::compact;
        return result;
    }();
    constexpr auto compiled = clap::detail::static_text{help.usage(schema, "app")};
    CHECK(help.usage(schema, "app") ==
          "Usage: app [-xz] [ALL] [-q (quiet)] [--only] -o FILE -c FILE [-h] (help) INPUT\n");
    CHECK(help.usage(schema, "app") == compiled.view());
}
