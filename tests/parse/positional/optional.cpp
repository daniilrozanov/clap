#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <filesystem>
#include <optional>
namespace {
struct Args {
    std::string source;
    int retries = 3;
    std::optional<std::string> label = std::nullopt;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("optional positionals fill from left to right", "[parse][optional]") {
    parse_test::success(Args{"source", 3, std::nullopt}, {"app", "source"});
    parse_test::success(Args{"source", 5, std::nullopt}, {"app", "source", "5"});
    parse_test::success(Args{"source", 5, "tag"}, {"app", "source", "5", "tag"});
}
TEST_CASE("default does not allow positional skipping", "[parse][optional]") {
    parse_test::error<Args>({"app", "source", "tag"}, clap::parse_errc::invalid_value, 2, "'RETRIES'");
}

TEST_CASE("empty brace initializers make trailing positional values optional", "[parse][optional]") {
    struct pair {
        int first;
        int second{};
        bool operator==(const pair &) const = default;
    };
    struct triple {
        int first;
        int second{};
        int third{};
        bool operator==(const triple &) const = default;
    };
    parse_test::success(pair{1, 0}, {"app", "1"});
    parse_test::success(triple{1, 0, 0}, {"app", "1"});
    parse_test::success(triple{1, 2, 0}, {"app", "1", "2"});
    parse_test::success(triple{1, 2, 3}, {"app", "1", "2", "3"});
}

TEMPLATE_TEST_CASE("positional optional supports every builtin value receiver", "[parse][optional]", short,
                   unsigned short, int, unsigned, long, unsigned long, long long, unsigned long long, signed char,
                   unsigned char, float, double, long double, char, bool, std::string, std::string_view,
                   std::filesystem::path) {
    using T = TestType;
    struct Optional {
        std::optional<T> value;
        bool operator==(const Optional &) const = default;
    };
    parse_test::success(Optional{std::nullopt}, {"app"});
    parse_test::success(Optional{parse_test::one<T>()}, {"app", "1"});
}
