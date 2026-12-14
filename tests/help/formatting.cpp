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

constexpr std::string_view expected =
    "Usage: copy [-o PATH] [--format FORMAT] [--verbose] [-H] [--version] SOURCE... DEST\n"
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
static_assert(annotated.view().starts_with("Manual for copy\n\nInvocation: copy [-o PATH] "));
static_assert(annotated.view().contains(" SOURCE... TARGET\n"));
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
    CHECK(text.contains(" SOURCE... TARGET\n"));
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
         .expected = "Usage: app [--all] [--quiet] [-x] [-z] [--only] --output FILE --config FILE INPUT\n"},
        {.options = clap::usage::detailed,
         .expected = "Usage: app [-a | --all] [-q | --quiet] [-x] [-z] [--only] "
                     "(--output FILE | -o FILE) (-c FILE | --config FILE) INPUT\n"},
        {.options = {.mode = clap::usage::mode::clustered},
         .expected = "Usage: app [-aqxz] [--only] --output FILE -c FILE INPUT\n"},
        {.options = clap::usage::compact, .expected = "Usage: app [-aqxz] [--only] -o FILE -c FILE INPUT\n"},
        {.options = {.mode = clap::usage::mode::clustered, .names = clap::usage::names::prefer_long},
         .expected = "Usage: app [-xz] [--all] [--quiet] [--only] --output FILE --config FILE INPUT\n"},
        {.options = {.mode = clap::usage::mode::clustered, .names = clap::usage::names::all},
         .expected = "Usage: app [-xz] [-a | --all] [-q | --quiet] [--only] "
                     "(--output FILE | -o FILE) (-c FILE | --config FILE) INPUT\n"},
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
          "Usage: app (-f | --format N) [-c] [-x | --number N] [-i DIR | --include DIR]... "
          "[--color | --no-color] [-b | -B]\n");
    CHECK(compact.usage(schema, "app") == "Usage: app [-cxb] -f [-i DIR]... [--color]\n");
    compact.options.usage.names = clap::usage::names::prefer_long;
    CHECK(compact.usage(schema, "app") == "Usage: app [-cb] --format N [--number N] [--include DIR]... [--color]\n");
    compact.options.usage.names = clap::usage::names::all;
    CHECK(compact.usage(schema, "app") ==
          "Usage: app [-c] (-f | --format N) [-x | --number N] [-i DIR | --include DIR]... "
          "[--color | --no-color] [-b | -B]\n");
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
    CHECK(compact.usage(root, "app") == "Usage: app [-aHV] COMMAND\n");
    CHECK(compact.usage(child, "app run") == "Usage: app run [-qH]\n");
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
