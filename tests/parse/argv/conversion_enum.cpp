#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <optional>
#include <vector>
namespace {
enum class Format {
    Text,
    Json[[ = clap::enum_name, = clap::enum_name("application/json") ]],
    Yaml
};
enum class Word {
    VeryVerbose,
    HTTPServer,
    __number_of_lines,
    oneTwoTHREE
};
enum class Explicit {
    First[[= clap::enum_name("one")]],
    Second[[ = clap::enum_name, = clap::enum_name("two") ]],
    Third[[= clap::enum_name("Mixed-Case")]]
};
struct Args {
    Format value;
    bool operator==(const Args &) const = default;
};
struct WordArgs {
    Word value;
    bool operator==(const WordArgs &) const = default;
};
struct ExplicitArgs {
    Explicit value;
    bool operator==(const ExplicitArgs &) const = default;
};
} // namespace
TEST_CASE("enum names infer kebab-case and explicit aliases extend or replace them",
          "[parse][stage10][enum]") {
    parse_test::success(Args{Format::Text}, {"app", "text"});
    parse_test::success(Args{Format::Json}, {"app", "json"});
    parse_test::success(Args{Format::Json}, {"app", "application/json"});
    parse_test::success(Args{Format::Yaml}, {"app", "yaml"});
    parse_test::success(WordArgs{Word::VeryVerbose}, {"app", "very-verbose"});
    parse_test::success(WordArgs{Word::HTTPServer}, {"app", "http-server"});
    parse_test::success(WordArgs{Word::__number_of_lines}, {"app", "number-of-lines"});
    parse_test::success(WordArgs{Word::oneTwoTHREE}, {"app", "one-two-three"});
    parse_test::success(ExplicitArgs{Explicit::First}, {"app", "one"});
    parse_test::success(ExplicitArgs{Explicit::Second}, {"app", "second"});
    parse_test::success(ExplicitArgs{Explicit::Second}, {"app", "two"});
    parse_test::success(ExplicitArgs{Explicit::Third}, {"app", "Mixed-Case"});
}
TEST_CASE("enum lookup is exact and not numeric", "[parse][stage10][enum]") {
    for (auto value : {"Text", "Json", "Yaml", "0"}) {
        INFO("value: " << value);
        parse_test::error<Args>({"app", value}, clap::parse_errc::invalid_value, 1, "value");
    }
    parse_test::error<ExplicitArgs>({"app", "first"}, clap::parse_errc::invalid_value, 1, "value");
    for (auto value : {"third", "mixed-case"}) {
        INFO("value: " << value);
        parse_test::error<ExplicitArgs>({"app", value}, clap::parse_errc::invalid_value, 1,
                                        "value");
    }
}

TEST_CASE("distinct enumerators may share an underlying value", "[parse][stage10][enum]") {
    enum class Same {
        One = 1,
        Other = 1
    };
    struct Receiver {
        Same value;
        bool operator==(const Receiver &) const = default;
    };
    parse_test::success(Receiver{Same::One}, {"app", "one"});
    parse_test::success(Receiver{Same::Other}, {"app", "other"});
}

TEMPLATE_TEST_CASE("enum conversion works with each receiver shape", "[parse][stage10][enum]",
                   Format, std::optional<Format>, std::vector<Format>) {
    struct Positional {
        TestType value;
        bool operator==(const Positional &) const = default;
    };
    struct Named {
        [[= clap::long_arg]] TestType value;
        bool operator==(const Named &) const = default;
    };
    const TestType value{Format::Json};
    parse_test::success(Positional{value}, {"app", "application/json"});
    parse_test::success(Named{value}, {"app", "--value", "application/json"});
}

TEST_CASE("enum errors are not rerouted or repaired by later assignments",
          "[parse][stage10][enum]") {
    struct Named {
        [[= clap::long_arg]] Format value = Format::Text;
    };
    parse_test::error<Named>({"app", "--value", "bad", "--value", "json"},
                             clap::parse_errc::invalid_value, 2, "value");
    struct Positional {
        Format value;
        std::optional<std::string> tail;
    };
    parse_test::error<Positional>({"app", "bad"}, clap::parse_errc::invalid_value, 1, "value");
}
