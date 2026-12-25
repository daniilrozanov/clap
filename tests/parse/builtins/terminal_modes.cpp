#include "../support.hpp"
#include <limits>
#include <optional>
#include <vector>

namespace {
struct Value {
    [[= clap::long_arg("output")]] std::string output;
    bool operator==(const Value &) const = default;
};
struct Positional {
    std::vector<std::string> values;
    bool operator==(const Positional &) const = default;
};
struct Raw {
    [[= clap::remainder]] std::vector<std::string> values;
    bool operator==(const Raw &) const = default;
};
struct Prefixed {
    std::string image;
    [[= clap::remainder]] std::vector<std::string> values;
    bool operator==(const Prefixed &) const = default;
};
} // namespace

TEST_CASE("help spellings may be ordinary named values", "[parse][modes]") {
    constexpr const char *names[]{"--help", "-h"};
    for (auto text : names)
        parse_test::success(Value{text}, {"app", "--output", text});
}

TEST_CASE("separator and raw capture suppress help recognition", "[parse][modes]") {
    parse_test::success(Positional{{"--help", "-h"}}, {"app", "--", "--help", "-h"});
    parse_test::success(Raw{{"--help", "-h"}}, {"app", "--help", "-h"});
    parse_test::success<Raw, clap::settings{.help = false}>(Raw{{"--help", "-h"}}, {"app", "--help", "-h"});
    parse_test::success(Prefixed{"image", {"--help", "-h"}}, {"app", "image", "--help", "-h"});
}

TEST_CASE("immediate root capture hides configured help in every usage preset", "[parse][help][remainder]") {
    constexpr clap::settings settings{.help_names = {clap::long_arg("assist"), clap::short_arg('H')}};
    parse_test::success<Raw, settings>(Raw{{"--assist", "-H", "--"}}, {"app", "--assist", "-H", "--"});
    constexpr auto &schema = clap::detail::command_schema<Raw, settings>;
    CHECK(schema.help_bindings().size() == 2);
    const clap::usage::options presets[]{clap::usage::minimal, clap::usage::compact, clap::usage::detailed};
    for (const auto preset : presets) {
        const clap::default_help help{.options = {.usage = preset}};
        CHECK(help.usage(schema, "app") == "Usage: app [VALUES...]\n");
    }
    CHECK(clap::default_help{}.options_section(schema).empty());
}

TEST_CASE("help remains available before required and optional remainder prefixes", "[parse][help][remainder]") {
    const auto required = parse_test::help<Prefixed>({"app", "--help"});
    CHECK(required.contains("[-h] IMAGE [VALUES...]"));
    CHECK(required.contains("-h, --help"));

    struct Profile {
        std::optional<std::string> workspace;
        [[= clap::remainder]] std::vector<std::string> values;
        bool operator==(const Profile &) const = default;
    };
    const auto optional = parse_test::help<Profile>({"app", "-h"});
    CHECK(optional.contains("[-h] [WORKSPACE] [VALUES...]"));
    CHECK(optional.contains("-h, --help"));
    parse_test::success(Profile{"-x", {"y"}}, {"app", "--", "-x", "y"});
    parse_test::success(Profile{"dev", {"-h", "--"}}, {"app", "dev", "-h", "--"});
}

TEST_CASE("help does not mask repetition or overflow errors", "[parse][modes]") {
    struct Repeat {
        [[ = clap::long_arg("value"), = clap::on_repeat(clap::repeat_policy::error) ]] int value = 0;
    };
    struct Overflow {
        [[ = clap::count, = clap::short_arg('v'),
           = clap::long_arg("max", std::numeric_limits<int>::max()) ]] int value = 0;
    };
    parse_test::error<Repeat>({"app", "--value", "1", "--value", "2", "--help"}, clap::parse_errc::repeated_argument, 3,
                              "--value");
    parse_test::error<Overflow>({"app", "--max", "-v", "--help"}, clap::parse_errc::invalid_value, 2, "-v");
}
