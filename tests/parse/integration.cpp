#include "support.hpp"
#include <variant>
#include <vector>

namespace flatten_scanner {
struct value {
    [[= clap::long_arg]] int number;
};
} // namespace flatten_scanner

template <>
struct clap::scanner<flatten_scanner::value> {
    static std::expected<flatten_scanner::value, clap::scan_error> scan(std::string_view text) noexcept {
        const auto number = clap::scanner<int>::scan(text);
        if (!number)
            return std::unexpected(number.error());
        return flatten_scanner::value{*number};
    }
};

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

TEST_CASE("workflow combines positional aliases and includes", "[parse][integration]") {
    parse_test::success(Build{"project", "bin", {"src", "lib"}},
                        {"app", "--include", "src", "project", "-obin", "--include=lib"});
}
TEST_CASE("workflow combines parent options and nested commands", "[parse][integration]") {
    parse_test::success(Root{2, Tools{Build{"project", "bin", {"default"}}}},
                        {"app", "-vv", "tools", "build", "project", "--output", "bin"});
}
TEST_CASE("workflow forwards a raw child command", "[parse][integration]") {
    parse_test::success(Root{1, Tools{Run{"image", {"--", "echo", "--help"}}}},
                        {"app", "-v", "tools", "run", "image", "--", "echo", "--help"});
}
TEST_CASE("workflow converts repeated values before terminal requests", "[parse][integration]") {
    struct Limits {
        [[ = clap::long_arg("limit"), = clap::long_arg("unlimited", 0) ]] unsigned limit = 1;
    };
    parse_test::help<Limits>({"app", "--limit", "2", "--unlimited", "--help", "--limit", "bad"});
    parse_test::error<Limits>({"app", "--limit", "bad", "--unlimited", "--help"}, clap::parse_errc::invalid_value, 2,
                              "limit");
}

TEST_CASE("recursive flatten assigns actual leaves with shared named behavior", "[parse][integration][flatten]") {
    struct values {
        [[ = clap::long_arg, = clap::long_arg("fast", 7) ]] int limit = 2;
        [[ = clap::short_arg('v'), = clap::count, = clap::long_arg("quiet", 0) ]] unsigned verbosity = 9;
        [[= clap::long_arg]] std::optional<int> maybe;
        [[ = clap::long_arg, = clap::delimiter(";") ]] std::vector<std::string_view> include = {"default"};
        [[= clap::long_arg]] bool color = true;
        values &operator=(const values &) = delete;
    };
    struct bundle {
        [[= clap::flatten]] values inner;
    };
    struct sibling {
        [[= clap::long_arg]] int other = 6;
    };
    struct args {
        [[= clap::long_arg]] int before = 1;
        [[= clap::flatten]] bundle nested;
        [[= clap::flatten]] sibling adjacent;
        [[= clap::long_arg]] int after = 3;
    };
    constexpr clap::settings options{.negative_names = true};
    parse_test::inspect<args, options>({"app", "--before=4", "--fast", "-vv", "--quiet", "-v", "--maybe=0",
                                        "--include=a;b", "--include=c", "--no-color", "--other=8", "--after=5"},
                                       [](const auto &actual) {
                                           CHECK(actual.before == 4);
                                           CHECK(actual.after == 5);
                                           CHECK(actual.adjacent.other == 8);
                                           CHECK(actual.nested.inner.limit == 7);
                                           CHECK(actual.nested.inner.verbosity == 1);
                                           CHECK(actual.nested.inner.maybe == 0);
                                           CHECK(actual.nested.inner.include ==
                                                 std::vector<std::string_view>{"a", "b", "c"});
                                           CHECK_FALSE(actual.nested.inner.color);
                                       });
    parse_test::inspect<args>({"app"}, [](const auto &actual) {
        CHECK(actual.nested.inner.limit == 2);
        CHECK(actual.nested.inner.verbosity == 0);
        CHECK_FALSE(actual.nested.inner.maybe);
        CHECK(actual.nested.inner.include == std::vector<std::string_view>{"default"});
    });
    parse_test::error<args, clap::settings{.on_repeat = clap::repeat_policy::error}>(
        {"app", "--fast", "--limit=9"}, clap::parse_errc::repeated_argument, 2, "limit");
    parse_test::error<args>({"app", "--limit", "bad", "--fast"}, clap::parse_errc::invalid_value, 2, "limit");
}

TEST_CASE("explicit flatten overrides a scalar scanner only at its annotated boundary",
          "[parse][integration][flatten]") {
    struct args {
        [[= clap::long_arg]] flatten_scanner::value scalar;
        [[= clap::flatten]] flatten_scanner::value nested;
    };
    parse_test::inspect<args>({"app", "--scalar=3", "--number=4"}, [](const auto &actual) {
        CHECK(actual.scalar.number == 3);
        CHECK(actual.nested.number == 4);
    });
}

TEST_CASE("flattened positional fragments share vector suffix routing", "[parse][integration][flatten]") {
    struct sources {
        [[ = clap::min_items(2), = clap::delimiter(";") ]] std::vector<int> values = {99};
    };
    struct destination {
        std::string_view output;
        int mode;
    };
    struct args {
        int prefix;
        [[= clap::flatten]] sources nested;
        [[= clap::long_arg]] bool verbose;
        [[= clap::flatten]] destination suffix;
    };
    parse_test::inspect<args>({"app", "1", "2;3", "--verbose", "out", "4"}, [](const auto &actual) {
        CHECK(actual.prefix == 1);
        CHECK(actual.nested.values == std::vector<int>{2, 3});
        CHECK(actual.verbose);
        CHECK(actual.suffix.output == "out");
        CHECK(actual.suffix.mode == 4);
    });
    parse_test::error<args>({"app", "1"}, clap::parse_errc::missing_required_argument, std::nullopt, "values");
    parse_test::error<args>({"app", "1", "2;3", "out"}, clap::parse_errc::missing_required_argument, std::nullopt,
                            "mode");
    parse_test::error<args>({"app", "1", "2;bad", "out", "4"}, clap::parse_errc::invalid_value, 2, "values");
}

TEST_CASE("flattened selectors preserve enclosing command scope and canonical help paths",
          "[parse][integration][flatten]") {
    struct options {
        [[= clap::long_arg]] int value = 1;
    };
    struct[[ = clap::command_name("run"), = clap::command_name("r") ]] child {
        [[= clap::flatten]] options nested;
    };
    struct selector {
        [[= clap::subcommand]] std::variant<std::monostate, child> command;
    };
    struct args {
        int prefix;
        [[= clap::flatten]] selector nested;
        [[= clap::long_arg]] int value = 2;
        [[= clap::long_arg]] bool parent;
    };
    parse_test::inspect<args>({"app", "--value=3", "8", "r", "--value=4"}, [](const auto &actual) {
        CHECK(actual.value == 3);
        CHECK(actual.prefix == 8);
        REQUIRE(std::holds_alternative<child>(actual.nested.command));
        CHECK(std::get<child>(actual.nested.command).nested.value == 4);
    });
    const auto selected = parse_test::help<args>({"app", "8", "r", "--help"});
    const auto requested = parse_test::help<args>({"app", "8", "help", "r"});
    REQUIRE(selected);
    REQUIRE(requested);
    CHECK(*selected == *requested);
    CHECK(selected->starts_with("Usage: args PREFIX run "));
    parse_test::error<args>({"app", "8", "r", "--parent"}, clap::parse_errc::unknown_option, 3, "parent");
    parse_test::error<args>({"app", "8", "r", "9"}, clap::parse_errc::unexpected_argument, 3, "9");
}
