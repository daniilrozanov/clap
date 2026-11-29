#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <optional>
#include <type_traits>
namespace {
struct Args {
    std::string source;
    int retries = 3;
    std::optional<std::string> label = std::nullopt;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("optional positionals fill from left to right", "[parse][stage08][optional]") {
    parse_test::success(Args{"source", 3, std::nullopt}, {"app", "source"});
    parse_test::success(Args{"source", 5, std::nullopt}, {"app", "source", "5"});
    parse_test::success(Args{"source", 5, "tag"}, {"app", "source", "5", "tag"});
}
TEST_CASE("default does not allow positional skipping", "[parse][stage08][optional]") {
    parse_test::error<Args>({"app", "source", "tag"}, clap::parse_errc::invalid_value, 2,
                            "retries");
}

TEMPLATE_TEST_CASE("positional optional supports every builtin value receiver",
                   "[parse][stage08][optional]", short, unsigned short, int, unsigned, long,
                   unsigned long, long long, unsigned long long, signed char, unsigned char, float,
                   double, long double, char, bool, std::string) {
    using T = TestType;
    struct Optional {
        std::optional<T> value;
        bool operator==(const Optional &) const = default;
    };
    const T value = [] {
        if constexpr (std::is_same_v<T, std::string>)
            return T("1");
        else if constexpr (std::is_same_v<T, char>)
            return T('1');
        else
            return T(1);
    }();
    parse_test::success(Optional{std::nullopt}, {"app"});
    parse_test::success(Optional{value}, {"app", "1"});
}
