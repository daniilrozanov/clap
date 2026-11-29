#include "../support.hpp"
#include <variant>
#include <vector>

namespace {
struct Build {
    std::string project;
    [[ = clap::short_arg('o'), = clap::long_arg("output") ]] std::string output = "a.out";
    [[= clap::long_arg("include")]] std::vector<std::string> include = {"default"};
    bool operator==(const Build &) const = default;
};
struct Run {
    std::string image;
    [[= clap::remainder]] std::vector<std::string> command;
    bool operator==(const Run &) const = default;
};
struct Tools {
    [[= clap::subcommand]] std::variant<Build, Run> command;
    bool operator==(const Tools &) const = default;
};
struct Root {
    [[ = clap::short_arg('v'), = clap::count ]] unsigned verbosity = 0;
    [[= clap::subcommand]] std::variant<Tools> command;
    bool operator==(const Root &) const = default;
};
} // namespace

TEST_CASE("workflow combines positional aliases and includes", "[parse][stage18][integration]") {
    parse_test::success(Build{"project", "bin", {"src", "lib"}},
                        {"app", "--include", "src", "project", "-obin", "--include=lib"});
}
TEST_CASE("workflow combines parent options and nested commands", "[parse][stage18][integration]") {
    parse_test::success(Root{2, Tools{Build{"project", "bin", {"default"}}}},
                        {"app", "-vv", "tools", "build", "project", "--output", "bin"});
}
TEST_CASE("workflow forwards a raw child command", "[parse][stage18][integration]") {
    parse_test::success(Root{1, Tools{Run{"image", {"--", "echo", "--help"}}}},
                        {"app", "-v", "tools", "run", "image", "--", "echo", "--help"});
}
TEST_CASE("workflow converts repeated values before terminal requests",
          "[parse][stage18][integration]") {
    struct Limits {
        [[ = clap::long_arg("limit"), = clap::long_arg("unlimited", 0) ]] unsigned limit = 1;
    };
    parse_test::help<Limits>({"app", "--limit", "2", "--unlimited", "--help", "--limit", "bad"});
    parse_test::error<Limits>({"app", "--limit", "bad", "--unlimited", "--help"},
                              clap::parse_errc::invalid_value, 2, "limit");
}
