#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <type_traits>
#include <vector>
namespace {
struct Args {
    [[ = clap::long_arg("include"), = clap::long_arg("inc") ]] std::vector<std::string> include = {"default"};
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("named collections replace defaults then accumulate", "[parse][collection]") {
    parse_test::success(Args{{"default"}}, {"app"});
    parse_test::success(Args{{""}}, {"app", "--include", ""});
    parse_test::success(Args{{"a", "b"}}, {"app", "--include", "a", "--inc=b"});
    parse_test::success(Args{{"a", "b"}}, {"app", "--include", "a,b"});
}
TEST_CASE("named collections consume one token", "[parse][collection]") {
    parse_test::error<Args>({"app", "--include", "a", "extra"}, clap::parse_errc::unexpected_argument, 3, "extra");
    parse_test::error<Args>({"app", "--include", "a,b", "extra"}, clap::parse_errc::unexpected_argument, 3, "extra");
    parse_test::error<Args>({"app", "--include"}, clap::parse_errc::missing_value, 1, "include");
}

TEST_CASE("delimited and single occurrences append in order through all aliases", "[parse][collection][delimiter]") {
    struct Mixed {
        [[ = clap::short_arg('I'), = clap::long_arg("include"), = clap::long_arg("inc") ]] std::vector<std::string>
            include = {"default"};
        [[= clap::short_arg('v')]] bool verbose;
        bool operator==(const Mixed &) const = default;
    };
    constexpr clap::settings strict{.on_repeat = clap::repeat_policy::error};
    parse_test::success<Mixed, strict>(Mixed{{"a", "b", "c", "d", "e", "f", "a", "g"}, true},
                                       {"app", "--include", "a", "--inc=b,c", "-Id", "-vIe,f", "--include", "a,g"});
    parse_test::success(Args{{"a", "b", "c"}}, {"app", "--include=a,b", "--inc", "c"});
    parse_test::success(Args{{"a", "b", "c"}}, {"app", "--include", "a", "--inc=b,c"});
}

TEST_CASE("field delimiters override global settings including both disable forms", "[parse][collection][delimiter]") {
    struct Policies {
        [[= clap::long_arg]] std::vector<std::string> inherited;
        [[ = clap::long_arg, = clap::delimiter("::") ]] std::vector<std::string> custom;
        [[ = clap::long_arg, = clap::delimiter(clap::no_delim) ]] std::vector<std::string> none;
        [[ = clap::long_arg, = clap::delimiter("") ]] std::vector<std::string> empty;
        bool operator==(const Policies &) const = default;
    };
    const std::initializer_list<std::string_view> input{"app",    "--inherited", "a,b;c::d", "--custom", "a,b;c::d",
                                                        "--none", "a,b;c::d",    "--empty",  "a,b;c::d"};
    parse_test::success(Policies{{"a", "b;c::d"}, {"a,b;c", "d"}, {"a,b;c::d"}, {"a,b;c::d"}}, input);
    parse_test::success<Policies, clap::settings{.delimiter = ";"}>(
        Policies{{"a,b", "c::d"}, {"a,b;c", "d"}, {"a,b;c::d"}, {"a,b;c::d"}}, input);
    parse_test::success<Policies, clap::settings{.delimiter = "::"}>(
        Policies{{"a,b;c", "d"}, {"a,b;c", "d"}, {"a,b;c::d"}, {"a,b;c::d"}}, input);
    const Policies disabled{{"a,b;c::d"}, {"a,b;c", "d"}, {"a,b;c::d"}, {"a,b;c::d"}};
    parse_test::success<Policies, clap::settings{.delimiter = clap::no_delim}>(disabled, input);
    parse_test::success<Policies, clap::settings{.delimiter = ""}>(disabled, input);
    parse_test::success<Args, clap::settings{.delimiter = clap::no_delim}>(
        Args{{"a,b", "c,d", ""}}, {"app", "--include", "a,b", "--inc=c,d", "--include="});
}

TEST_CASE("delimiter splitting preserves empty elements and literal bytes", "[parse][collection][delimiter]") {
    parse_test::success(Args{{"", ""}}, {"app", "--include=,"});
    parse_test::success(Args{{"", "a", "", "b", ""}}, {"app", "--include", ",a,,b,"});
    parse_test::success(Args{{"", "a", "", "", "b", ""}},
                        {"app", "--include=", "--include=a,", "--inc", "", "--include", "b,"});
    parse_test::success(Args{{" a", " b "}}, {"app", "--include", " a, b "});
    parse_test::success(Args{{"\"a", "b\"", "c\\", "d"}}, {"app", "--include", "\"a,b\",c\\,d"});
    parse_test::success<Args, clap::settings{.delimiter = "::"}>(Args{{"", "a", "", "b", ""}},
                                                                 {"app", "--include=::a::::b::"});
    parse_test::success<Args, clap::settings{.delimiter = "aa"}>(Args{{"", "a"}}, {"app", "--include", "aaa"});
    parse_test::success(Args{{"--help", "--", "-x"}}, {"app", "--include", "--help,--,-x"});
}

TEST_CASE("bare no_delim disables splitting for named and positional vectors", "[parse][collection][delimiter]") {
    struct Disabled {
        [[ = clap::long_arg, = clap::short_arg('v'), = clap::no_delim ]] std::vector<std::string> values = {"default"};
        [[= clap::no_delim]] std::vector<std::string> rest;
        bool operator==(const Disabled &) const = default;
    };
    parse_test::success(Disabled{{"default"}, {}}, {"app"});
    const Disabled expected{{"a,b;c", "", "d,e;f"}, {"g,h;i", ""}};
    const std::initializer_list<std::string_view> input{"app",      "--values=a,b;c", "-v",    "",
                                                        "--values", "d,e;f",          "g,h;i", ""};
    parse_test::success(expected, input);
    parse_test::success<Disabled, clap::settings{.delimiter = ";"}>(expected, input);
}

TEST_CASE("named collection conversion stops on the first bad element", "[parse][collection]") {
    struct Integers {
        [[= clap::long_arg]] std::vector<int> values = {4, 5};
    };
    parse_test::error<Integers>({"app", "--values", "1", "--values", "bad", "--values", "2"},
                                clap::parse_errc::invalid_value, 4, "values");
    parse_test::error<Integers>({"app", "--values", "1,bad,2", "--values", "3", "--help"},
                                clap::parse_errc::invalid_value, 2, "values");
    for (const auto text : {"", ",1", "1,,2", "1,"})
        parse_test::error<Integers>({"app", "--values", text}, clap::parse_errc::invalid_value, 2, "values");
    parse_test::error<Integers>({"app", "--values=1, 2"}, clap::parse_errc::invalid_value, 1, "values");
}

TEMPLATE_TEST_CASE("named collection supports permitted builtin elements", "[parse][collection]", short, unsigned short,
                   int, unsigned, long, unsigned long, long long, unsigned long long, signed char, unsigned char, float,
                   double, long double, char, std::string, std::string_view) {
    using T = TestType;
    struct Collection {
        [[= clap::long_arg]] std::vector<T> values;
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
    parse_test::success(Collection{{value, value}}, {"app", "--values", "1", "--values", "1"});
    parse_test::success(Collection{{value, value}}, {"app", "--values", "1,1"});
}

TEST_CASE("string view collections borrow delimiter slices without changing input",
          "[parse][collection][string_view]") {
    struct args {
        [[= clap::long_arg]] std::vector<std::string_view> values = {"default"};
        std::vector<std::string_view> rest;
    };
    STATIC_REQUIRE_FALSE(noexcept(clap::parse<args>(0, nullptr)));
    parse_test::argv_input input{"app", "--values=,a,,b,", "--values", "tail", "x,,"};
    const auto result = clap::parse<args>(input.argc(), input.argv());
    REQUIRE(result);
    REQUIRE(std::holds_alternative<args>(*result));
    const auto &actual = std::get<args>(*result);
    REQUIRE(actual.values == std::vector<std::string_view>{"", "a", "", "b", "", "tail"});
    CHECK(actual.values[0].data() == input.storage[1].data() + 9);
    CHECK(actual.values[1].data() == input.storage[1].data() + 10);
    CHECK(actual.values[4].data() == input.storage[1].data() + input.storage[1].size());
    CHECK(actual.values[5].data() == input.storage[3].data());
    REQUIRE(actual.rest == std::vector<std::string_view>{"x", "", ""});
    CHECK(actual.rest[0].data() == input.storage[4].data());
    CHECK(actual.rest[2].data() == input.storage[4].data() + input.storage[4].size());
    CHECK(input.storage[1] == "--values=,a,,b,");
    CHECK(input.storage[4] == "x,,");
}

TEST_CASE("collection strings survive input destruction", "[parse][collection]") {
    auto result = [] {
        parse_test::argv_input input{"app", "--include", std::string(300, 'x') + "," + std::string(300, 'y')};
        return clap::parse<Args>(input.argc(), input.argv());
    }();
    REQUIRE(result);
    REQUIRE(std::holds_alternative<Args>(*result));
    CHECK(std::get<Args>(*result).include == std::vector<std::string>{std::string(300, 'x'), std::string(300, 'y')});
}
