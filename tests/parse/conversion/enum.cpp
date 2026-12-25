#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <cstdint>
#include <limits>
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

template <typename Underlying>
void parse_local_enum() {
    enum class Local : Underlying {
        first = std::numeric_limits<Underlying>::min(),
        second = 19
    };
    struct Receiver {
        Local value;
        bool operator==(const Receiver &) const = default;
    };
    parse_test::success(Receiver{Local::first}, {"app", "first"});
    parse_test::success(Receiver{Local::second}, {"app", "second"});
}
} // namespace
TEST_CASE("enum names infer kebab-case and explicit aliases extend or replace them", "[parse][enum]") {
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
TEST_CASE("enum lookup is exact and not numeric", "[parse][enum]") {
    constexpr std::string_view invalid[]{"Text", "Json", "Yaml", "0"};
    for (auto value : invalid)
        parse_test::error<Args>({"app", value}, clap::parse_errc::invalid_value, 1, "'VALUE'");
    constexpr std::string_view invalid_aliases[]{"first", "third", "mixed-case"};
    for (auto value : invalid_aliases)
        parse_test::error<ExplicitArgs>({"app", value}, clap::parse_errc::invalid_value, 1, "'VALUE'");
}

TEST_CASE("distinct enumerators may share an underlying value", "[parse][enum]") {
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

TEST_CASE("same-named local enums retain their receiver types", "[parse][enum]") {
    enum class Local : int {
        first = 31,
        second = 52
    };
    struct Receiver {
        Local value;
        bool operator==(const Receiver &) const = default;
    };
    parse_test::success(Receiver{Local::first}, {"app", "first"});
    parse_local_enum<int>();
    parse_local_enum<unsigned>();
}

TEST_CASE("enum choices preserve full-width values and empty enums", "[parse][enum]") {
    enum class Wide : std::uint64_t {
        low = 19,
        high = std::numeric_limits<std::uint64_t>::max(),
        same = high
    };
    struct Receiver {
        Wide value;
        bool operator==(const Receiver &) const = default;
    };
    parse_test::success(Receiver{Wide::low}, {"app", "low"});
    parse_test::success(Receiver{Wide::high}, {"app", "high"});
    parse_test::success(Receiver{Wide::same}, {"app", "same"});
    enum class Empty : std::uint8_t {
    };
    struct EmptyReceiver {
        Empty value;
    };
    STATIC_REQUIRE(noexcept(clap::parse<EmptyReceiver>(0, nullptr)));
    parse_test::error<EmptyReceiver>({"app", "anything"}, clap::parse_errc::invalid_value, 1, "'VALUE'");
    parse_test::error<EmptyReceiver>({"app", ""}, clap::parse_errc::invalid_value, 1, "'VALUE'");
}

TEMPLATE_TEST_CASE("enum conversion works with each receiver shape", "[parse][enum]", Format, std::optional<Format>,
                   std::vector<Format>) {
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

TEST_CASE("enum errors are not rerouted or repaired by later assignments", "[parse][enum]") {
    struct Named {
        [[= clap::long_arg]] Format value = Format::Text;
    };
    parse_test::error<Named>({"app", "--value", "bad", "--value", "json"}, clap::parse_errc::invalid_value, 2,
                             "--value");
    struct Positional {
        Format value;
        std::optional<std::string> tail;
    };
    parse_test::error<Positional>({"app", "bad"}, clap::parse_errc::invalid_value, 1, "'VALUE'");
}

TEST_CASE("enum collections split before alias lookup while remainders scan whole tokens", "[parse][enum][delimiter]") {
    enum class Value : std::uint8_t {
        empty[[= clap::enum_name("")]],
        text,
        pair[[ = clap::enum_name, = clap::enum_name("a,b") ]]
    };
    struct Values {
        [[= clap::long_arg]] std::vector<Value> values;
        bool operator==(const Values &) const = default;
    };
    parse_test::success(Values{{Value::empty, Value::text, Value::empty}}, {"app", "--values=,text,"});
    parse_test::success<Values, clap::settings{.delimiter = clap::no_delim}>(Values{{Value::pair}},
                                                                             {"app", "--values=a,b"});
    parse_test::error<Values>({"app", "--values=text,a,b"}, clap::parse_errc::invalid_value, 1, "--values");
    struct raw {
        [[= clap::remainder]] std::vector<Value> values;
        bool operator==(const raw &) const = default;
    };
    parse_test::success(raw{{Value::pair, Value::empty, Value::pair}}, {"app", "a,b", "", "pair"});
}
