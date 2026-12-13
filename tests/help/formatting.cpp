#include <clap/help.h>

#include <catch2/catch_test_macros.hpp>

#include <clap/annotations.h>
#include <clap/detail/schema.h>
#include <clap/detail/utils.h>
#include <clap/settings.h>

#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace {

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

constexpr std::string_view expected = "Usage: copy SOURCE... DEST [-o PATH] [--format FORMAT] [--verbose]\n"
                                      "\nCopy inputs\n"
                                      "\nArguments:\n"
                                      "  SOURCE... (required) (repeatable) (minimum 2 items)  Input files\n"
                                      "  DEST (required)  Destination\n"
                                      "\nOptions:\n"
                                      "  -o PATH, --output PATH (optional)  Destination override\n"
                                      "  --format FORMAT, --json (optional)\n"
                                      "    Choices: json j (JSON output) text (Text output)\n"
                                      "  --verbose, --no-verbose (optional)\n"
                                      "  -H, --assist  Show help\n"
                                      "  --version  Show version\n";

static_assert(generated.view() == expected);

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

    constexpr std::string field(const clap::help_schema &schema, const clap::help_field &field) const {
        auto text = clap::default_help::field(schema, field);
        if (field.identifier.view() == "output")
            text += "    Use '-' for standard output.\n";
        return text;
    }

    constexpr std::string section(std::string_view title, std::string_view entries) const {
        return clap::default_help::section(title == "Options" ? "Flags" : title, entries);
    }

    constexpr std::string footer(const clap::help_schema &schema, std::string_view) const {
        return "End of " + std::string(schema.names().front().view()) + " manual";
    }
};

constexpr auto annotated = clap::detail::static_text{annotated_help{}(command, "copy")};
static_assert(annotated.view().starts_with("Manual for copy\n\nInvocation: copy SOURCE... TARGET "));
static_assert(annotated.view().contains("  TARGET (required)  Destination\n"));
static_assert(annotated.view().contains("Use '-' for standard output."));
static_assert(annotated.view().contains("\nFlags:\n"));

struct[[ = clap::command_name("build"), = clap::command_name("b"), = clap::description("Build target") ]] build {};

struct root {
    [[= clap::subcommand]] std::variant<std::monostate, build> command;
};

struct command_help : clap::default_help {
    constexpr std::string command_entry(const clap::help_schema &schema) const {
        return clap::default_help::command_entry(schema) + "    Consult the build manual.\n";
    }

    constexpr std::string builtin(std::span<const clap::help_binding> bindings, std::string_view description) const {
        return clap::default_help::builtin(bindings, "Built-in: " + std::string(description));
    }
};

} // namespace

TEST_CASE("default help renders schema metadata at compile time and runtime", "[help]") {
    initialized = 0;
    const auto text = clap::default_help{}(command, "copy");
    CHECK(text == expected);
    CHECK(text == generated.view());
    CHECK(initialized == 0);

    std::string path = "runtime copy";
    CHECK(clap::default_help{}(command, path).starts_with("Usage: runtime copy SOURCE... DEST "));
}

TEST_CASE("default help composes overridden steps without losing defaults", "[help]") {
    const auto text = annotated_help{}(command, "copy");
    CHECK(text == annotated.view());
    CHECK(text.starts_with("Manual for copy\n\nInvocation: copy SOURCE... TARGET "));
    CHECK(text.contains("\nAbout: Copy inputs\n"));
    CHECK(text.contains("\nArguments:\n  SOURCE... (required) (repeatable) (minimum 2 items)"));
    CHECK(text.contains("  TARGET (required)  Destination\n"));
    CHECK(text.contains("\nFlags:\n  -o PATH, --output PATH (optional)  Destination override\n"
                        "    Use '-' for standard output.\n"));
    CHECK(text.contains("Choices: json j (JSON output) text (Text output)"));
    CHECK(text.ends_with("\nEnd of copy manual\n"));
}

TEST_CASE("default help composes overridden command and builtin entries", "[help]") {
    constexpr auto &schema = clap::detail::command_schema<root, clap::settings{}>;
    constexpr auto compiled = clap::detail::static_text{command_help{}(schema, "root")};
    const auto text = command_help{}(schema, "root");
    CHECK(text == compiled.view());
    CHECK(text.contains("\nOptions:\n  -h, --help  Built-in: Show help\n"));
    CHECK(text.contains("\nCommands:\n  build, b  Build target\n    Consult the build manual.\n"));
    CHECK(text.contains("  help [COMMAND...]  Show help for this command or a subcommand\n"));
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
