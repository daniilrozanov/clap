#include "support.hpp"

#include <array>
#include <cstdint>
#include <format>
#include <limits>
#include <type_traits>
#include <utility>

namespace diagnostic_test {
namespace {
using enum clap::parse_errc;

struct empty {};

struct named {
    [[ = clap::long_arg, = clap::short_arg('v'), = clap::on_repeat(clap::repeat_policy::error) ]] int value;
};

struct commands {
    struct child {};
    [[ = clap::subcommand, = clap::value_name("ACTION") ]] std::variant<child> command;
};
} // namespace

TEST_CASE("short groups identify the unknown member and stop there", "[parse][errors]") {
    struct flags {
        [[= clap::short_arg('n')]] bool dry_run;
        [[ = clap::short_arg('v'), = clap::count ]] unsigned verbose;
    };
    diagnostic<flags>({"app", "-nvvzv"}, expect(unknown_option, at(1, "-nvvzv", 4, 1)), {"'-z'", "'-nvvzv'"});
    diagnostic<flags>({"app", "-n\x1bv"}, expect(unknown_option, at(1, "-n\x1bv", 2, 1)),
                      {R"('-\x1b')", R"('-n\x1bv')"});
}

TEST_CASE("option errors distinguish spellings from attached values", "[parse][errors]") {
    struct options {
        [[= clap::long_arg]] bool debug;
        [[= clap::short_arg('q')]] bool quiet;
        [[ = clap::short_arg('j'), = clap::long_arg, = clap::on_repeat(clap::repeat_policy::error) ]] int jobs;
    };
    const auto check = [](std::string_view token, clap::parse_errc code, std::size_t offset, std::string_view fragment,
                          std::string_view spelling) {
        diagnostic<options>({"app", "--jobs=2", token}, expect(code, at(2, token, offset, fragment.size())),
                            {quoted(spelling)});
    };
    check("--typo=bad", unknown_option, 0, "--typo", "--typo");
    check("--debug=off", unexpected_value, 8, "off", "--debug");
    check("--help=", unexpected_value, 7, "", "--help");
    check("-qj", missing_value, 2, "j", "-j");
    check("--jobs=bad", repeated_argument, 0, "--jobs", "--jobs");
    check("-qjbad", repeated_argument, 2, "j", "-j");
    diagnostic<options>({"app", "-qj"}, expect(missing_value, at(1, "-qj", 2)), {"'-j'", "'-qj'"});
    diagnostic<options>({"app", "-j1", "-qj2"}, expect(repeated_argument, at(2, "-qj2", 2, 1)), {"'-j'", "'-qj2'"});
}

TEST_CASE("option diagnostics identify the spelling and rejected input", "[parse][errors]") {
    diagnostic<empty>({"app", "--unknown"}, expect(unknown_option, at(1, "--unknown")),
                      {"unknown option", "'--unknown'"});
    diagnostic<empty>({"app", "-z"}, expect(unknown_option, at(1, "-z", 1)), {"unknown option", "'-z'"});
    diagnostic<named>({"app", "--value"}, expect(missing_value, at(1, "--value")), {"missing value", "'--value'"});
    diagnostic<named>({"app", "-v"}, expect(missing_value, at(1, "-v", 1)), {"missing value", "'-v'"});
    diagnostic<named>({"app", "--value=bad"}, rejected_attachment(at(1, "--value=bad", 8)),
                      {"invalid value", "'bad'", "'--value'"});
    diagnostic<named>({"app", "-v", "bad"}, rejected(at(2, "bad")), {"invalid value", "'bad'", "'-v'"});
    diagnostic<named>({"app", "--value", "1", "--value", "2"}, expect(repeated_argument, at(3, "--value")),
                      {"repeated argument", "'--value'"});

    struct flags {
        [[= clap::long_arg]] bool flag;
    };
    diagnostic<flags>({"app", "--flag=false"}, expect(unexpected_value, at(1, "--flag=false", 7)),
                      {"unexpected value", "'false'", "'--flag'"});
    diagnostic<empty>({"app", "--help=value"}, expect(unexpected_value, at(1, "--help=value", 7)),
                      {"unexpected value", "'value'", "'--help'"});

    struct counter {
        [[ = clap::long_arg, = clap::count,
           = clap::long_arg("max", std::numeric_limits<unsigned>::max()) ]] unsigned count;
    };
    diagnostic<counter>({"app", "--max", "--count"}, expect(invalid_value, at(2, "--count")),
                        {"counter overflow", "'--count'"});
}

TEST_CASE("only the beginning of a short suffix explains literal equals", "[parse][errors]") {
    struct numbers {
        [[= clap::short_arg('1')]] bool one;
        [[ = clap::short_arg('n'), = clap::delimiter("n") ]] std::vector<int> values;
    };
    const auto check = [](std::string_view first, std::string_view second, std::size_t offset, bool attached) {
        const auto text = diagnostic<numbers>({"app", first, second},
                                              rejected(at(2, second, offset), malformed, attached), {"'-n'", "'=2'"});
        CHECK(text.contains("'=' is part") == attached);
        CHECK_FALSE(text.contains("omit it or use a space"));
        CHECK(text.contains("'-1n=2'") == (attached && offset == 3));
    };
    check("-1", "-1n=2", 3, true);
    check("-n", "-1n=2", 3, false);
    check("-1", "-n1n=2", 4, false);
    check("-n", "=2", 0, false);
    check("-1", "-n=2", 2, true);
}

TEST_CASE("positional and command diagnostics use labels and canonical paths", "[parse][errors]") {
    struct positional {
        int value;
    };
    diagnostic<empty>({"app", "extra"}, expect(unexpected_argument, at(1, "extra")),
                      {"unexpected argument", "'extra'"});
    diagnostic<empty>({"app", ""}, expect(unexpected_argument, at(1, "")), {"unexpected argument", "''"});
    diagnostic<positional>({"app", "bad"}, rejected(at(1, "bad")), {"invalid value", "'bad'", "'VALUE'"});
    diagnostic<named>({"app"}, expect(missing_required_argument), {"missing required option", "'--value' or '-v'"});
    diagnostic<positional>({"app"}, expect(missing_required_argument), {"missing required argument", "'VALUE'"});
    diagnostic<commands>({"app", "unknown"}, expect(unknown_command, at(1, "unknown")),
                         {"commands:", "unknown command", "'unknown'", "'ACTION'", "'child'", "'help'"});
    diagnostic<commands>({"app", "--", "child"},
                         expect(command_recognition_disabled, at(2, "child"), clap::input_context::after_separator),
                         {"commands:", "cannot select", "'child'", "'ACTION'", "after '--'", "before '--'"});
    diagnostic<commands>({"app"}, expect(missing_command),
                         {"commands:", "missing command", "'ACTION'", "'child'", "'help'"});
}

TEST_CASE("diagnostics escape input without changing the borrowed fragment", "[parse][errors]") {
    constexpr std::string_view value = "--value='\\\n\t\r\x1b\x7f";
    diagnostic<named>({"app", value}, rejected_attachment(at(1, value, 8)), {R"('\'\\\n\t\r\x1b\x7f')"});
    constexpr std::string_view option = "--bad\nname=secret";
    const auto unknown =
        diagnostic<empty>({"app", option}, expect(unknown_option, at(1, option, 0, 10)), {R"('--bad\nname')"});
    CHECK_FALSE(unknown.contains("secret"));
    diagnostic<empty>({"app", "\a\b\f\v"}, expect(unexpected_argument, at(1, "\a\b\f\v")),
                      {"unexpected argument", R"('\a\b\f\v')"});
}

namespace {
template <typename Args>
void missing_argument(std::initializer_list<std::string_view> args, std::string_view label) {
    diagnostic<Args>(args, expect(missing_required_argument), {"missing required argument", quoted(label)});
}

template <typename Args>
void minimum(std::initializer_list<std::string_view> args, std::string_view label, std::size_t required,
             std::size_t supplied = 0, clap::input_context context = clap::input_context::ordinary) {
    diagnostic<Args>(args, too_few(supplied, context),
                     {quoted(label), std::format("at least {}", required), std::format("got {}", supplied)});
}
} // namespace

TEST_CASE("flattened receivers use resolved labels and their own command's path", "[parse][errors]") {
    struct book {
        [[= clap::value_name("BOOK_ID")]] int id;
    };
    struct edition {
        [[= clap::value_name("EDITION_ID")]] int id;
    };
    struct press {
        [[= clap::flatten]] book source;
        [[= clap::flatten]] edition target;
    };
    missing_argument<press>({"app"}, "BOOK_ID");
    missing_argument<press>({"app", "4"}, "EDITION_ID");
    struct labels {
        [[= clap::value_name("")]] int first;
        [[= clap::value_name("ID")]] int second;
        [[= clap::value_name("ID")]] int third;
    };
    missing_argument<labels>({"app"}, "");
    missing_argument<labels>({"app", "1"}, "ID");
    missing_argument<labels>({"app", "1", "2"}, "ID");
    struct controls {
        [[ = clap::short_arg('l'), = clap::long_arg ]] int limit;
    };
    struct[[ = clap::command_name("fire"), = clap::command_name("f") ]] fire {
        [[= clap::flatten]] controls settings;
    };
    struct inspect {};
    struct kiln {
        [[= clap::flatten]] controls settings;
        [[= clap::subcommand]] std::variant<fire, inspect> action;
    };
    const auto missing = [](std::initializer_list<std::string_view> args, std::string_view owner) {
        const auto text = diagnostic<kiln>(args, expect(missing_required_argument), {"'-l' or '--limit'"});
        CHECK(text.starts_with(std::string(owner) + ":"));
    };
    missing({"app", "-l800", "f"}, "kiln fire");
    missing({"app", "f", "--limit=900"}, "kiln");
    missing({"app", "f"}, "kiln fire");
    parse_test::inspect<kiln>({"app", "-l800", "f", "--limit=900"}, [](const auto &args) {
        CHECK(args.settings.limit == 800);
        CHECK(std::get<fire>(args.action).settings.limit == 900);
    });
    diagnostic<kiln>({"app", "help", "x"}, expect(unknown_command, at(2, "x"), clap::input_context::help_target),
                     {"kiln:", "unknown command", "'x'", "'ACTION'", "'fire'", "'f'", "'inspect'"});
}

TEST_CASE("minimum sources and missing destination have distinct diagnostics", "[parse][errors][min_items]") {
    struct copy {
        [[= clap::min_items(1)]] std::vector<std::string> sources;
        std::string destination;
    };
    minimum<copy>({"app"}, "SOURCES", 1);
    missing_argument<copy>({"app", "file"}, "DESTINATION");
    missing_argument<copy>({"app", "a,b"}, "DESTINATION");

    struct pair {
        [[= clap::min_items(2)]] std::vector<std::string> sources = {"default", "other"};
        std::string destination;
    };
    minimum<pair>({"app"}, "SOURCES", 2);
    minimum<pair>({"app", "--"}, "SOURCES", 2, 0, clap::input_context::after_separator);
    minimum<pair>({"app", "a"}, "SOURCES", 2, 1);
    missing_argument<pair>({"app", "a", "b"}, "DESTINATION");
    missing_argument<pair>({"app", "a,b"}, "DESTINATION");
}

TEST_CASE("optional and defaulted prefixes keep their operands before a minimum vector", "[parse][errors][min_items]") {
    struct optional {
        std::optional<std::string> prefix;
        [[= clap::min_items(1)]] std::vector<std::string> values;
        bool operator==(const optional &) const = default;
    };
    minimum<optional>({"app"}, "VALUES", 1);
    minimum<optional>({"app", "p"}, "VALUES", 1);
    parse_test::success(optional{"p", {"v"}}, {"app", "p", "v"});

    struct defaulted {
        std::string prefix = "default";
        [[= clap::min_items(1)]] std::vector<std::string> values = {"initializer"};
        bool operator==(const defaulted &) const = default;
    };
    minimum<defaulted>({"app"}, "VALUES", 1);
    minimum<defaulted>({"app", "p"}, "VALUES", 1);
    parse_test::success(defaulted{"p", {"v"}}, {"app", "p", "v"});
}

TEST_CASE("a missing child option retains its aliases and choices after input destruction", "[parse][errors]") {
    enum class mode : std::uint8_t {
        off,
        on
    };
    struct child {
        [[ = clap::short_arg('m'), = clap::long_arg("enable", mode::on) ]] mode selection;
    };
    struct root {
        [[= clap::subcommand]] std::variant<std::monostate, commands, child> action;
    };
    const auto error = [] {
        parse_test::argv_input input{"app", "child"};
        auto result = clap::parse<root>(input.argc(), input.argv());
        REQUIRE_FALSE(result);
        check_error(result.error(), expect(missing_required_argument), input);
        return std::move(result).error();
    }();
    CHECK(error.code() == missing_required_argument);
    REQUIRE_FALSE(error.location());
    const auto text = error.to_string();
    CHECK(text.starts_with("root child"));
    CHECK(text.contains("'-m' or '--enable'"));
    check_choices(text, {"off", "on"});
    diagnostic<root>({"app", "help", "child", "extra"},
                     expect(unexpected_argument, at(3, "extra"), clap::input_context::help_target),
                     {"root child:", "'extra'"});
}

TEST_CASE("structured errors have nonthrowing accessors and defer formatting", "[parse][errors]") {
    STATIC_REQUIRE(std::is_aggregate_v<clap::input_location>);
    STATIC_REQUIRE(std::is_trivially_copyable_v<clap::parse_error<named>>);
    STATIC_REQUIRE(std::is_nothrow_copy_constructible_v<clap::parse_error<named>>);
    STATIC_REQUIRE(std::is_nothrow_move_constructible_v<clap::parse_error<named>>);
    constexpr clap::input_location location{.argument_index = 1, .token = "-x", .offset = 1, .length = 1};
    STATIC_REQUIRE(location.fragment() == "x");
    constexpr clap::scan_error error{clap::scan_error::invalid_scanned_value, "message"};
    STATIC_REQUIRE(error.code() == clap::scan_error::invalid_scanned_value);
    STATIC_REQUIRE(std::string_view{error.msg()} == "message");
    STATIC_REQUIRE(std::is_trivially_copyable_v<clap::scan_error>);
    STATIC_REQUIRE(noexcept(clap::scan_error{clap::scan_error::invalid_scanned_value, ""}));
    STATIC_REQUIRE(noexcept(error.code()));
    STATIC_REQUIRE(noexcept(error.msg()));
    char message[] = "caller-owned message";
    constexpr std::array codes{clap::scan_error::end_of_input,
                               clap::scan_error::invalid_scanned_value,
                               clap::scan_error::invalid_literal,
                               clap::scan_error::invalid_fill,
                               clap::scan_error::length_too_short,
                               clap::scan_error::value_positive_overflow,
                               clap::scan_error::value_negative_overflow,
                               clap::scan_error::value_positive_underflow,
                               clap::scan_error::value_negative_underflow};
    for (const auto code : codes) {
        CAPTURE(code);
        const clap::scan_error borrowed{code, message};
        CHECK(borrowed.code() == code);
        CHECK(borrowed.msg() == message);
    }

    parse_test::argv_input input{"app", "--value=bad"};
    const auto result = clap::parse<named>(input.argc(), input.argv());
    REQUIRE_FALSE(result);
    const auto &failure = result.error();
    STATIC_REQUIRE(noexcept(failure.code()));
    STATIC_REQUIRE(noexcept(failure.location()->fragment()));
    STATIC_REQUIRE(noexcept(failure.context()));
    STATIC_REQUIRE(noexcept(failure.starts_attached_value()));
    STATIC_REQUIRE(noexcept(failure.cause()));
    STATIC_REQUIRE(noexcept(failure.supplied()));
    STATIC_REQUIRE_FALSE(noexcept(failure.to_string()));
    check_error(failure, rejected_attachment(at(1, "--value=bad", 8)), input);
    CHECK(std::string_view{failure.cause()->msg()} == "Invalid value");
    CHECK_FALSE(failure.to_string().contains("Invalid value"));
    CHECK(std::format("{}", failure) == failure.to_string());
}

TEST_CASE("the scanner cause and owned text survive input destruction", "[parse][errors]") {
    auto result = [] {
        parse_test::argv_input input{"app", "--value", "invalid"};
        const auto failure = clap::parse<named>(input.argc(), input.argv());
        REQUIRE_FALSE(failure);
        check_error(failure.error(), rejected(at(2, "invalid")), input);
        return std::pair{failure.error(), failure.error().to_string()};
    }();
    REQUIRE(result.first.cause());
    CHECK(std::string_view{result.first.cause()->msg()} == "Invalid value");
    CHECK(result.second.contains("'invalid'"));
    CHECK(result.second.contains("'--value'"));
}
} // namespace diagnostic_test
