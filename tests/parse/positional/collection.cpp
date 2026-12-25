#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <filesystem>
#include <optional>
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
        [[= clap::delimiter(":")]] std::vector<std::string> rest = {"default"};
        bool operator==(const Layout &) const = default;
    };
    parse_test::success<Layout, clap::settings{.delimiter = clap::no_delim}>(Layout{"a:b", {"", "c", "", "d", ""}},
                                                                             {"app", "a:b", ":c::d:"});
    parse_test::success<Args, clap::settings{.delimiter = clap::no_delim}>(Args{"a", false, {"b,c", "", "d,e"}},
                                                                           {"app", "a", "b,c", "", "d,e"});
    struct Disabled {
        [[= clap::delimiter(clap::no_delim)]] std::vector<std::string> rest;
        bool operator==(const Disabled &) const = default;
    };
    parse_test::success(Disabled{{"a,b", "c,d"}}, {"app", "a,b", "c,d"});
}

TEST_CASE("a vector reserves the last eligible token for the destination", "[parse][collection][delimiter]") {
    struct Copy {
        std::vector<std::string> sources;
        std::string destination;
        bool operator==(const Copy &) const = default;
    };
    parse_test::success(Copy{{"a", "b"}, "out"}, {"app", "a", "b", "out"});
    parse_test::success(Copy{{}, "out"}, {"app", "out"});
    parse_test::error<Copy>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt, "'DESTINATION'");
    parse_test::success(Copy{{"a", "b"}, "out"}, {"app", "a,b", "out"});
    parse_test::error<Copy>({"app", "a,b"}, clap::parse_errc::missing_required_argument, std::nullopt, "'DESTINATION'");
    parse_test::success(Copy{{"a", "b", "c"}, "out"}, {"app", "a", "b,c", "out"});
    parse_test::error<Copy>({"app", "a", "b,c"}, clap::parse_errc::missing_required_argument, std::nullopt,
                            "'DESTINATION'");
    parse_test::success<Copy, clap::settings{.delimiter = clap::no_delim}>(Copy{{}, "a,b"}, {"app", "a,b"});
    parse_test::error<Copy, clap::settings{.delimiter = ":"}>(
        {"app", "a:b"}, clap::parse_errc::missing_required_argument, std::nullopt, "'DESTINATION'");
}

TEST_CASE("required suffixes fill left to right within the selected command", "[parse][collection][command]") {
    struct Move {
        std::string prefix;
        [[= clap::delimiter(";")]] std::vector<std::string> values = {"default"};
        [[= clap::long_arg]] std::string label = "";
        int first;
        std::string second;
        bool operator==(const Move &) const = default;
    };
    struct Root {
        [[= clap::subcommand]] std::variant<Move> command;
        bool operator==(const Root &) const = default;
    };
    parse_test::success(Root{Move{"p", {"default"}, "", 1, "a:b"}}, {"app", "move", "p", "1", "a:b"});
    parse_test::success(Root{Move{"p;q", {"a", "b"}, "x;y", -3, "--help"}},
                        {"app", "move", "p;q", "a", "--label", "x;y", "b", "--", "-3", "--help"});
    parse_test::success<Root, clap::settings{.delimiter = clap::no_delim}>(
        Root{Move{"p", {"a", "b", "c", "", "d", ""}, "", 1, "out"}},
        {"app", "move", "p", "a", "b", "c", ";d;", "1", "out"});
    parse_test::success<Root, clap::settings{.delimiter = clap::no_delim, .split_after_separator = false}>(
        Root{Move{"p", {"a", "b"}, "", 1, "out;2026"}}, {"app", "move", "p", "a;b", "1", "--", "out;2026"});
    parse_test::error<Root>({"app", "move", "p", "1"}, clap::parse_errc::missing_required_argument, std::nullopt,
                            "'SECOND'");
    const auto help = parse_test::help<Root>({"app", "move", "--help"});
    CHECK(help.starts_with("Usage: root move [--label LABEL] [-h] PREFIX [VALUES...] FIRST SECOND\n"));
}

TEST_CASE("required and optional singles fill before the trailing collection", "[parse][collection]") {
    struct required_prefix {
        int first;
        int second;
        std::vector<int> rest;
        bool operator==(const required_prefix &) const = default;
    };
    parse_test::error<required_prefix>({"app", "1"}, clap::parse_errc::missing_required_argument, std::nullopt,
                                       "'SECOND'");
    parse_test::success(required_prefix{1, 2, {}}, {"app", "1", "2"});
    parse_test::success(required_prefix{1, 2, {3, 4}}, {"app", "1", "2", "3,4"});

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

TEST_CASE("positional minima count supplied elements before the required suffix", "[parse][collection][min_items]") {
    struct Copy {
        [[= clap::min_items(1)]] std::vector<std::string> sources;
        std::string destination;
        bool operator==(const Copy &) const = default;
    };
    parse_test::success(Copy{{"file"}, "out"}, {"app", "file", "out"});
    parse_test::success(Copy{{"a", "b"}, "out"}, {"app", "a", "b", "out"});
    parse_test::success(Copy{{"a", "b"}, "out"}, {"app", "a,b", "out"});
    parse_test::success(Copy{{"a", "b", "c", "d"}, "out"}, {"app", "a", "b", "c,d", "out"});

    struct Pair {
        [[= clap::min_items(2)]] std::vector<std::string> sources = {"default", "other", "extra"};
        std::string destination;
        bool operator==(const Pair &) const = default;
    };
    parse_test::success(Pair{{"a", "b"}, "out"}, {"app", "a", "b", "out"});
    parse_test::success(Pair{{"a", "b"}, "out"}, {"app", "a,b", "out"});
    parse_test::success(Pair{{"a", "b", "c"}, "out"}, {"app", "a,b,c", "out"});
    parse_test::success(Pair{{"", ""}, "out"}, {"app", ",", "out"});
    parse_test::success(Pair{{"", ""}, "out"}, {"app", "", "", "out"});
    constexpr clap::settings options{.split_after_separator = false};
    parse_test::success<Pair, options>(Pair{{"a", "", "b,c"}, "out,2026"}, {"app", "a,", "--", "b,c", "out,2026"});
    parse_test::success<Pair, options>(Pair{{"a,b", ""}, "out"}, {"app", "--", "a,b", "", "out"});
    parse_test::error<Pair, options>({"app", "--", "a,b", "out"}, clap::parse_errc::missing_required_argument,
                                     std::nullopt, "'DESTINATION'");
}

TEST_CASE("explicit zero minima preserve vector defaults and suffix routing", "[parse][collection][min_items]") {
    struct Copy {
        [[= clap::min_items(0)]] std::vector<std::string> sources = {"default"};
        std::string destination;
        bool operator==(const Copy &) const = default;
    };
    parse_test::success(Copy{{"default"}, "out"}, {"app", "out"});
    parse_test::success(Copy{{"a", "b"}, "out"}, {"app", "a,b", "out"});
    parse_test::success(Copy{{"a", "b"}, "out"}, {"app", "a", "b", "out"});
    parse_test::error<Copy>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt, "'DESTINATION'");
    struct Trailing {
        [[= clap::min_items(0)]] std::vector<std::string> sources = {"default"};
        bool operator==(const Trailing &) const = default;
    };
    parse_test::success(Trailing{{"default"}}, {"app"});
    parse_test::success(Trailing{{"a"}}, {"app", "a"});
}

TEST_CASE("positional minima respect effective delimiter settings", "[parse][collection][min_items]") {
    struct Pair {
        [[= clap::min_items(2)]] std::vector<std::string> sources;
        std::string destination;
        bool operator==(const Pair &) const = default;
    };
    parse_test::success<Pair, clap::settings{.delimiter = ":"}>(Pair{{"a", "b"}, "out"}, {"app", "a:b", "out"});
    parse_test::error<Pair, clap::settings{.delimiter = clap::no_delim}>(
        {"app", "a,b", "out"}, clap::parse_errc::missing_required_argument, std::nullopt, "'DESTINATION'");
    parse_test::success<Pair, clap::settings{.delimiter = clap::no_delim}>(Pair{{"a,b", "c"}, "out"},
                                                                           {"app", "a,b", "c", "out"});
    struct Override {
        [[ = clap::min_items(2), = clap::delimiter(";") ]] std::vector<std::string> sources;
        std::string destination;
        bool operator==(const Override &) const = default;
    };
    parse_test::success<Override, clap::settings{.delimiter = clap::no_delim}>(Override{{"a:b", "c"}, "out"},
                                                                               {"app", "a:b;c", "out"});
    struct Disabled {
        [[ = clap::min_items(2), = clap::no_delim ]] std::vector<std::string> sources;
        std::string destination;
        bool operator==(const Disabled &) const = default;
    };
    parse_test::error<Disabled>({"app", "a,b"}, clap::parse_errc::too_few_values, std::nullopt, "'SOURCES'");
    parse_test::success(Disabled{{"a,b", "c,d"}, "out"}, {"app", "a,b", "c,d", "out"});
}

TEST_CASE("minimum vectors preserve child prefixes options and multiple suffixes", "[parse][collection][min_items]") {
    struct Move {
        std::string prefix;
        [[= clap::min_items(2)]] std::vector<int> sources;
        [[ = clap::short_arg('q'), = clap::short_arg('9') ]] bool quiet;
        int first;
        [[ = clap::short_arg('l'), = clap::long_arg ]] std::string label = "";
        std::string destination;
        bool operator==(const Move &) const = default;
    };
    struct Root {
        [[= clap::subcommand]] std::variant<Move> command;
        bool operator==(const Root &) const = default;
    };
    parse_test::success(Root{Move{"p,q", {-1, 2, 3}, true, -4, "x,y", "--help"}},
                        {"app", "move", "p,q", "-9l", "x,y", "--", "-1", "2,3", "-4", "--help"});
    parse_test::success(Root{Move{"p,q", {1, 2, 3}, true, -4, "x,y", "--help"}},
                        {"app", "move", "p,q", "1", "-ql", "x,y", "2,3", "--", "-4", "--help"});
    parse_test::success(Root{Move{"p", {1, 2, 3, 4, 5, 6}, false, 7, "", "out"}},
                        {"app", "move", "p", "1,2", "3", "4", "5,6", "7", "out"});
    parse_test::error<Root>({"app", "move", "p", "1,2", "3", "bad", "5,broken"}, clap::parse_errc::invalid_value, 5,
                            "'SOURCES'");
    parse_test::error<Root>({"app", "move", "p", "-1"}, clap::parse_errc::unknown_option, 3, "-1");
    parse_test::error<Root>({"app", "move", "p", "1,2"}, clap::parse_errc::missing_required_argument, std::nullopt,
                            "'FIRST'");
    parse_test::error<Root>({"app", "move", "p", "1,2", "3"}, clap::parse_errc::missing_required_argument, std::nullopt,
                            "'DESTINATION'");
}

TEST_CASE("positional collections still recognize value options", "[parse][collection]") {
    struct Layout {
        std::vector<int> values;
        [[= clap::long_arg]] std::string output = "";
        bool operator==(const Layout &) const = default;
    };
    parse_test::success(Layout{{1, 2}, "file"}, {"app", "1", "--output", "file", "2"});
    parse_test::error<Layout>({"app", "1", "bad", "2"}, clap::parse_errc::invalid_value, 2, "'VALUES'");
    parse_test::error<Layout>({"app", "1", "2,bad,3"}, clap::parse_errc::invalid_value, 2, "'VALUES'");
    parse_test::error<Layout>({"app", "1,"}, clap::parse_errc::invalid_value, 1, "'VALUES'");
}

TEMPLATE_TEST_CASE("positional collection supports every builtin element", "[parse][collection]", short, unsigned short,
                   int, unsigned, long, unsigned long, long long, unsigned long long, signed char, unsigned char, float,
                   double, long double, char, bool, std::string, std::string_view, std::filesystem::path) {
    using T = TestType;
    struct Collection {
        std::vector<T> values;
        bool operator==(const Collection &) const = default;
    };
    const T value = parse_test::one<T>();
    parse_test::success(Collection{{}}, {"app"});
    parse_test::success(Collection{{value, value}}, {"app", "1", "1"});
    parse_test::success(Collection{{value, value}}, {"app", "1,1"});
}
