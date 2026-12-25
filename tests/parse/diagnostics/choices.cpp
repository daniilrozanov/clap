#include "support.hpp"

#include <cstdint>
#include <expected>

namespace custom_scan {
enum class speed : std::uint8_t {
    fast,
    safe
};
enum class code : std::uint8_t {
    fast[[= clap::enum_name("F")]],
    safe[[= clap::enum_name("S")]]
};
constexpr char message[] = "Invalid value: use F or S";
} // namespace custom_scan

template <>
struct clap::scanner<custom_scan::speed> : clap::scanner<custom_scan::code> {
    static std::expected<custom_scan::speed, clap::scan_error> scan(std::string_view text) noexcept {
        if (auto code = scanner<custom_scan::code>::scan(text))
            return *code == custom_scan::code::fast ? custom_scan::speed::fast : custom_scan::speed::safe;
        return std::unexpected(clap::scan_error{clap::scan_error::invalid_literal, custom_scan::message});
    }
};

namespace diagnostic_test {
namespace {
using enum clap::parse_errc;
using enum clap::input_context;

template <typename Args, clap::settings Settings = clap::settings{}>
void choices(std::initializer_list<std::string_view> args, const expected_error &expected, std::string_view subject,
             std::initializer_list<std::string_view> names) {
    const auto message = diagnostic<Args, Settings>(args, expected, {quoted(subject)});
    check_choices(message, names);
}

} // namespace

TEST_CASE("choices follow the matched action and the scanner used", "[parse][errors][enum]") {
    enum class format : std::uint8_t {
        json,
        html
    };
    struct options {
        [[
            = clap::long_arg, = clap::enum_flags, = clap::value_name("FORMAT"),
            = clap::on_repeat(clap::repeat_policy::error)
        ]] format output;
        [[= clap::long_arg]] custom_scan::speed mode = custom_scan::speed::fast;
    };
    const auto flag =
        diagnostic<options>({"app", "--json=no"}, expect(unexpected_value, at(1, "--json=no", 7)), {"'--json'"});
    CHECK_FALSE(flag.contains("FORMAT"));
    check_choices(flag, {});
    const auto missing =
        diagnostic<options>({"app"}, expect(missing_required_argument), {"'--output' or '--json' or '--html'"});
    check_choices(missing, {"json", "html"});
    choices<options>({"app", "--json", "--output=bad"}, expect(repeated_argument, at(2, "--output=bad", 0, 8)),
                     "--output", {});

    constexpr clap::scan_error reason{clap::scan_error::invalid_literal, custom_scan::message};
    const auto custom = diagnostic<options>(
        {"app", "--mode=fast"}, rejected_attachment(at(1, "--mode=fast", 7), reason), {"Invalid value: use F or S"});
    CHECK_FALSE(custom.contains("invalid value"));
    check_choices(custom, {});
    const auto help = parse_test::help<options>({"app", "--help"});
    REQUIRE(help);
    CHECK_FALSE(help->contains("fast"));
    CHECK(help->contains("json html"));
    parse_test::inspect<options>({"app", "--mode=S", "--html"},
                                 [](const auto &value) { CHECK(value.mode == custom_scan::speed::safe); });
}

TEST_CASE("choice eligibility follows the original operand even when conversion is delayed",
          "[parse][errors][enum][delimiter]") {
    enum class codec : std::uint8_t {
        a,
        pair[[ = clap::enum_name("a,b"), = clap::enum_name("a;b"), = clap::enum_name("a\0b") ]]
    };
    struct copy {
        [[= clap::long_arg]] std::vector<codec> modes;
        [[ = clap::long_arg, = clap::no_delim ]] std::vector<codec> raw;
        [[= clap::delimiter(";")]] std::vector<codec> sources;
        codec destination;
    };
    constexpr clap::settings whole{.split_after_separator = false};
    choices<copy, whole>({"app", "--modes=bad"}, rejected_attachment(at(1, "--modes=bad", 8)), "--modes", {"a", "a;b"});
    choices<copy, whole>({"app", "--raw=bad"}, rejected_attachment(at(1, "--raw=bad", 6)), "--raw",
                         {"a", "a,b", "a;b"});
    constexpr auto before = rejected(at(1, "bad"));
    constexpr auto after = rejected(at(2, "bad"), after_separator);
    choices<copy, whole>({"app", "bad", "--", "a"}, before, "SOURCES", {"a", "a,b"});
    choices<copy, whole>({"app", "bad", "--"}, before, "DESTINATION", {"a", "a,b"});
    choices<copy, whole>({"app", "--", "bad", "a"}, after, "SOURCES", {"a", "a,b", "a;b"});
    choices<copy, whole>({"app", "--", "bad"}, after, "DESTINATION", {"a", "a,b", "a;b"});
    choices<copy, whole>({"app"}, expect(missing_required_argument), "DESTINATION", {"a", "a,b"});
    choices<copy, whole>({"app", "--"}, expect(missing_required_argument, after_separator), "DESTINATION",
                         {"a", "a,b", "a;b"});
    choices<copy, whole>({"app", "--modes", "--"}, rejected(at(2, "--")), "--modes", {"a", "a;b"});
}

TEST_CASE("option-like enum aliases require positional routing to reach the scanner", "[parse][errors][enum]") {
    enum class mode : std::uint8_t {
        on,
        dash[[= clap::enum_name("-")]],
        stop[[= clap::enum_name("--")]],
        off[[= clap::enum_name("-no")]]
    };
    struct args {
        [[= clap::long_arg]] std::optional<mode> named;
        mode operand;
    };
    choices<args>({"app"}, expect(missing_required_argument), "OPERAND", {"on", "-"});
    choices<args>({"app", "bad"}, rejected(at(1, "bad")), "OPERAND", {"on", "-"});
    choices<args>({"app", "--", "bad"}, rejected(at(2, "bad"), after_separator), "OPERAND", {"on", "-", "--", "-no"});
    choices<args>({"app", "--named", "bad"}, rejected(at(2, "bad")), "--named", {"on", "-", "--", "-no"});
    const auto help = parse_test::help<args>({"app", "--help"});
    REQUIRE(help);
    CHECK(help->contains("Choices: on - -- (after -- only) -no (after -- only)"));
    parse_test::inspect<args>({"app", "--named", "--", "--", "-no"}, [](const auto &value) {
        CHECK(value.named == mode::stop);
        CHECK(value.operand == mode::off);
    });
    struct list {
        std::vector<mode> items;
    };
    parse_test::inspect<list>({"app", "on,-no"},
                              [](const auto &value) { CHECK(value.items == std::vector{mode::on, mode::off}); });
    choices<list>({"app", "bad"}, rejected(at(1, "bad")), "ITEMS", {"on", "-"});
    choices<list>({"app", "bad,on"}, rejected(at(1, "bad,on", 0, 3)), "ITEMS", {"on"});
    choices<list>({"app", "on,bad"}, rejected(at(1, "on,bad", 3)), "ITEMS", {"on", "-", "--", "-no"});
}

TEST_CASE("command choices distinguish ordinary selection from help traversal", "[parse][errors][command]") {
    struct[[ = clap::command_name("start"), = clap::command_name("s") ]] start {};
    struct stop {};
    struct tool {
        [[ = clap::subcommand, = clap::value_name("ACTION") ]] std::variant<start, stop> command;
    };
    choices<tool>({"app"}, expect(missing_command), "ACTION", {"start", "s", "stop", "help"});
    constexpr auto unknown = expect(unknown_command, at(1, "bad"));
    choices<tool>({"app", "bad"}, unknown, "ACTION", {"start", "s", "stop", "help"});
    choices<tool>({"app", "help", "help"}, expect(unknown_command, at(2, "help"), help_target), "ACTION",
                  {"start", "s", "stop"});
    const auto disabled = [](std::string_view token) {
        return expect(command_recognition_disabled, at(2, token), after_separator);
    };
    choices<tool>({"app", "--", "s"}, disabled("s"), "ACTION", {});
    const auto message = diagnostic<tool>({"app", "--", "nonexistent"}, disabled("nonexistent"));
    CHECK_FALSE(message.contains("place the command"));
    choices<tool, clap::settings{.help = false}>({"app", "bad"}, unknown, "ACTION", {"start", "s", "stop"});
}

TEST_CASE("split values identify the scanner input and expose CLI choices", "[parse][errors][delimiter]") {
    enum class warning : std::uint8_t {
        all,
        extra[[ = clap::enum_name, = clap::enum_name("more"), = clap::description("Extra checks") ]],
        pedantic
    };
    struct options {
        std::string_view source;
        [[ = clap::short_arg('W'), = clap::long_arg("warning") ]] std::vector<warning> warnings;
        [[= clap::long_arg]] std::vector<int> priority;
    };
    const auto text = diagnostic<options>({"app", "main.cpp", "-Wall,typo,extra"},
                                          rejected(at(2, "-Wall,typo,extra", 6, 4)), {"'typo'", "'-W'"});
    CHECK_FALSE(text.contains("Extra checks"));
    check_choices(text, {"all", "extra", "more", "pedantic"});
    const auto missing = diagnostic<options>(
        {"app", "main.cpp", "--warning"}, expect(missing_value, at(2, "--warning")), {"missing value", "'--warning'"});
    check_choices(missing, {"all", "extra", "more", "pedantic"});
    diagnostic<options>({"app", "main.cpp", "--priority=1,,3"},
                        rejected(at(2, "--priority=1,,3", 13, 0), clap::scan_error{clap::scan_error::end_of_input}),
                        {"''", "'--priority'", "Unexpected end of input"});
}
} // namespace diagnostic_test
