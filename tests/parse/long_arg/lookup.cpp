#include "../support.hpp"
namespace {
struct Args {
    [[
        = clap::long_arg("Log.Level"), = clap::long_arg("log_level"), = clap::long_arg("0.Log_Level-2"),
        = clap::long_arg("Verbose"), = clap::long_arg("verbose"),
        = clap::long_arg("this-name-is-longer-than-the-small-string-buffer")
    ]] bool value = false;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("explicit long names are matched exactly", "[parse][lookup]") {
    const std::string_view names[]{"--Log.Level", "--log_level", "--0.Log_Level-2",
                                   "--Verbose",   "--verbose",   "--this-name-is-longer-than-the-small-string-buffer"};
    for (auto name : names)
        parse_test::success(Args{true}, {"app", name});
    const std::string_view unknown_names[]{"--log.level", "--Log", "--log-level"};
    for (auto name : unknown_names)
        parse_test::error<Args>({"app", name}, clap::parse_errc::unknown_option, 1, name);
}
TEST_CASE("inferred long names and declared aliases address one field", "[parse][lookup]") {
    struct Names {
        [[ = clap::long_arg, = clap::long_arg("explicit_name"), = clap::long_arg("3rd") ]] bool outputFile = false;
        [[= clap::long_arg]] int __number_of_lines = 0;
        bool operator==(const Names &) const = default;
    };
    const std::string_view names[]{"--output-file", "--explicit_name", "--3rd"};
    for (auto name : names)
        parse_test::success(Names{true}, {"app", name});
    parse_test::success(Names{false, 3}, {"app", "--number-of-lines", "3"});
}

TEST_CASE("a single-letter inferred long name does not declare a short option", "[parse][lookup]") {
    struct args {
        [[= clap::long_arg]] int a;
    };
    parse_test::inspect<args>({"app", "--a=4"}, [](const auto &actual) { CHECK(actual.a == 4); });
    parse_test::error<args>({"app", "-a", "4"}, clap::parse_errc::unknown_option, 1, "-a");
}
