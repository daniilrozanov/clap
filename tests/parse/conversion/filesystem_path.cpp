#include "../support.hpp"

#include <filesystem>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

TEST_CASE("path scanning uses native construction on complete bounded text", "[parse][conversion][path]") {
    STATIC_REQUIRE_FALSE(noexcept(clap::scanner<std::filesystem::path>::scan(std::string_view{})));
    const char bytes[]{'a', '/', 'b', 'x'};
    const std::string_view inputs[]{std::string_view{}, {bytes, 3}, " relative path ", "~/a/../b", "/a/./b", "a\\b"};
    for (const auto text : inputs) {
        const auto result = clap::scanner<std::filesystem::path>::scan(text);
        REQUIRE(result);
        CHECK(result->native() == std::filesystem::path(text).native());
    }
}

TEST_CASE("paths own scalar optional and delimited collection values", "[parse][conversion][path]") {
    struct args {
        std::filesystem::path input;
        [[= clap::long_arg]] std::optional<std::filesystem::path> output;
        [[= clap::long_arg]] std::vector<std::filesystem::path> include;
    };
    STATIC_REQUIRE_FALSE(noexcept(clap::parse<args>(0, nullptr)));
    auto result = [] {
        parse_test::argv_input input{"app",         "dir/a,b",   "--output=",   "--include",
                                     "first,,last", "--include", "another path"};
        return clap::parse<args>(input.argc(), input.argv());
    }();
    REQUIRE(result);
    REQUIRE(std::holds_alternative<args>(*result));
    const auto &actual = std::get<args>(*result);
    CHECK(actual.input == std::filesystem::path("dir/a,b"));
    REQUIRE(actual.output);
    CHECK(actual.output->empty());
    CHECK(actual.include == std::vector<std::filesystem::path>{"first", "", "last", "another path"});
    parse_test::inspect<args>({"app", ""}, [](const auto &absent) {
        CHECK(absent.input.empty());
        CHECK_FALSE(absent.output);
        CHECK(absent.include.empty());
    });
    parse_test::error<args>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt, "input");
}

TEST_CASE("named paths preserve defaults and consume option-looking values", "[parse][conversion][path]") {
    struct args {
        [[ = clap::short_arg('o'), = clap::long_arg ]] std::filesystem::path output = "default";
    };
    parse_test::inspect<args>({"app"},
                              [](const auto &actual) { CHECK(actual.output == std::filesystem::path("default")); });
    parse_test::inspect<args>({"app", "-ofirst", "--output", "--help"},
                              [](const auto &actual) { CHECK(actual.output == std::filesystem::path("--help")); });
    parse_test::error<args>({"app", "--output"}, clap::parse_errc::missing_value, 1, "--output");
}

TEST_CASE("path remainders preserve whole tokens", "[parse][conversion][path]") {
    struct args {
        [[= clap::remainder]] std::vector<std::filesystem::path> paths;
    };
    parse_test::inspect<args>({"app", "a,b", "--help", "--", ""}, [](const auto &actual) {
        CHECK(actual.paths == std::vector<std::filesystem::path>{"a,b", "--help", "--", ""});
    });
}
