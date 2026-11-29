#include "../support.hpp"
#include <variant>
#include <vector>

namespace {
struct Files {
    [[= clap::short_arg('q')]] bool quiet = false;
    std::vector<std::string> values;
    bool operator==(const Files &) const = default;
};
struct Raw {
    std::string image;
    [[= clap::remainder]] std::vector<std::string> values;
    bool operator==(const Raw &) const = default;
};
struct Root {
    [[ = clap::short_arg('v'), = clap::count ]] int count = 0;
    [[= clap::long_arg("define")]] std::vector<std::string> definitions;
    [[= clap::subcommand]] std::variant<Files, Raw> command;
    bool operator==(const Root &) const = default;
};
} // namespace

TEST_CASE("parent accumulation finishes when the child is selected",
          "[parse][stage17][command][modes]") {
    parse_test::success(Root{2, {"a", "b"}, Files{true, {"x", "y"}}},
                        {"app", "-vv", "--define", "a", "--define", "b", "files", "x", "-q", "y"});
}

TEST_CASE("separator inside a child disables recognition for its remaining input",
          "[parse][stage17][command][modes]") {
    parse_test::success(Root{0, {}, Files{false, {"-q", "--help", "--"}}},
                        {"app", "files", "--", "-q", "--help", "--"});
}

TEST_CASE("child remainder captures before separator recognition",
          "[parse][stage17][command][modes]") {
    parse_test::success(Root{0, {}, Raw{"image", {"--", "--help"}}},
                        {"app", "raw", "image", "--", "--help"});
    parse_test::success(Root{0, {}, Raw{"image", {"--help"}}},
                        {"app", "raw", "--", "image", "--help"});
}

TEST_CASE("separator cannot satisfy required command selection",
          "[parse][stage17][command][modes]") {
    parse_test::error<Root>({"app", "--"}, clap::parse_errc::missing_command, std::nullopt,
                            "command");
    parse_test::argv_input input{"app", "--", "files"};
    auto result = clap::parse<Root>(input.argc(), input.argv());
    CHECK_FALSE(result.has_value());
    if (!result)
        CHECK_FALSE(result.error().message.empty());
}
