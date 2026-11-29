#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <type_traits>
#include <vector>
namespace {
struct Args {
    [[ = clap::long_arg("include"), = clap::long_arg("inc") ]] std::vector<std::string> include = {
        "default"};
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("named collections replace defaults then accumulate", "[parse][stage09][collection]") {
    parse_test::success(Args{{"default"}}, {"app"});
    parse_test::success(Args{{""}}, {"app", "--include", ""});
    parse_test::success(Args{{"a", "b"}}, {"app", "--include", "a", "--inc=b"});
    parse_test::success(Args{{"a,b"}}, {"app", "--include", "a,b"});
}
TEST_CASE("named collections consume one value", "[parse][stage09][collection]") {
    parse_test::error<Args>({"app", "--include", "a", "extra"},
                            clap::parse_errc::unexpected_argument, 3, "extra");
}

TEST_CASE("named collection conversion stops on the first bad element",
          "[parse][stage09][collection]") {
    struct Integers {
        [[= clap::long_arg]] std::vector<int> values = {4, 5};
    };
    parse_test::error<Integers>({"app", "--values", "1", "--values", "bad", "--values", "2"},
                                clap::parse_errc::invalid_value, 4, "values");
}

TEMPLATE_TEST_CASE("named collection supports permitted builtin elements",
                   "[parse][stage09][collection]", short, unsigned short, int, unsigned, long,
                   unsigned long, long long, unsigned long long, signed char, unsigned char, float,
                   double, long double, char, std::string) {
    using T = TestType;
    struct Collection {
        [[= clap::long_arg]] std::vector<T> values;
        bool operator==(const Collection &) const = default;
    };
    const T value = [] {
        if constexpr (std::is_same_v<T, std::string>)
            return T("1");
        else if constexpr (std::is_same_v<T, char>)
            return T('1');
        else
            return T(1);
    }();
    parse_test::success(Collection{{}}, {"app"});
    parse_test::success(Collection{{value, value}}, {"app", "--values", "1", "--values", "1"});
}

TEST_CASE("collection strings survive input destruction", "[parse][stage09][collection]") {
    auto result = [] {
        parse_test::argv_input input{"app", "--include", std::string(300, 'x')};
        return clap::parse<Args>(input.argc(), input.argv());
    }();
    REQUIRE(result);
    REQUIRE(std::holds_alternative<Args>(*result));
    CHECK(std::get<Args>(*result).include == std::vector<std::string>{std::string(300, 'x')});
}
