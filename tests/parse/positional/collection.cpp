#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <optional>
#include <type_traits>
#include <vector>
namespace {
struct Args {
    std::string input;
    [[= clap::long_arg("quiet")]] bool quiet = false;
    std::vector<std::string> extra = {"default"};
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("positional collection preserves defaults until first element", "[parse][collection]") {
    parse_test::success(Args{"a", false, {"default"}}, {"app", "a"});
    parse_test::success(Args{"a", false, {""}}, {"app", "a", ""});
    parse_test::success(Args{"a", true, {"b", "c"}}, {"app", "a", "b", "--quiet", "c"});
    parse_test::success(Args{"a,b", true, {"c", "d", "e", "f", "", "-g", "h"}},
                        {"app", "a,b", "c", "d,e", "--quiet", "f,", "--", "-g,h"});
}

TEST_CASE("positional vector delimiter overrides preserve scalar routing", "[parse][collection][delimiter]") {
    struct Layout {
        std::optional<std::string> first;
        [[= clap::delimiter("::")]] std::vector<std::string> rest = {"default"};
        bool operator==(const Layout &) const = default;
    };
    parse_test::success<Layout, clap::settings{.delimiter = clap::no_delim}>(Layout{"a::b", {"", "c", "", "d", ""}},
                                                                             {"app", "a::b", "::c::::d::"});
    parse_test::success<Args, clap::settings{.delimiter = clap::no_delim}>(Args{"a", false, {"b,c", "", "d,e"}},
                                                                           {"app", "a", "b,c", "", "d,e"});
    struct Disabled {
        [[= clap::delimiter(clap::no_delim)]] std::vector<std::string> rest;
        bool operator==(const Disabled &) const = default;
    };
    parse_test::success(Disabled{{"a,b", "c,d"}}, {"app", "a,b", "c,d"});
}

TEST_CASE("optional positional singles fill before the trailing collection", "[parse][collection]") {
    struct Layout {
        std::string required;
        std::optional<std::string> optional;
        std::vector<std::string> rest;
        bool operator==(const Layout &) const = default;
    };
    parse_test::success(Layout{"a", std::nullopt, {}}, {"app", "a"});
    parse_test::success(Layout{"a", "b", {}}, {"app", "a", "b"});
    parse_test::success(Layout{"a", "b", {"c", "d"}}, {"app", "a", "b", "c", "d"});
}

TEST_CASE("positional collections still recognize value options", "[parse][collection]") {
    struct Layout {
        std::vector<int> values;
        [[= clap::long_arg]] std::string output = "";
        bool operator==(const Layout &) const = default;
    };
    parse_test::success(Layout{{1, 2}, "file"}, {"app", "1", "--output", "file", "2"});
    parse_test::error<Layout>({"app", "1", "bad", "2"}, clap::parse_errc::invalid_value, 2, "values");
    parse_test::error<Layout>({"app", "1", "2,bad,3"}, clap::parse_errc::invalid_value, 2, "values");
    parse_test::error<Layout>({"app", "1,"}, clap::parse_errc::invalid_value, 1, "values");
}

TEMPLATE_TEST_CASE("positional collection supports every builtin element", "[parse][collection]", short, unsigned short,
                   int, unsigned, long, unsigned long, long long, unsigned long long, signed char, unsigned char, float,
                   double, long double, char, bool, std::string, std::string_view) {
    using T = TestType;
    struct Collection {
        std::vector<T> values;
        bool operator==(const Collection &) const = default;
    };
    const T value = [] {
        if constexpr (std::is_same_v<T, std::string> || std::is_same_v<T, std::string_view>)
            return T("1");
        else if constexpr (std::is_same_v<T, char>)
            return T('1');
        else
            return T(1);
    }();
    parse_test::success(Collection{{}}, {"app"});
    parse_test::success(Collection{{value, value}}, {"app", "1", "1"});
    parse_test::success(Collection{{value, value}}, {"app", "1,1"});
}
