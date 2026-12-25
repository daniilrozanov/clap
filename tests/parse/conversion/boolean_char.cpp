#include "../diagnostics/support.hpp"
#include <ranges>
#include <string>
#include <utility>
namespace {
struct Bool {
    bool value;
    bool operator==(const Bool &) const = default;
};
struct Char {
    char value;
    bool operator==(const Char &) const = default;
};
} // namespace
TEST_CASE("positional bool accepts all ASCII case variants", "[parse][boolean]") {
    const std::pair<std::string, bool> spellings[]{{"true", true}, {"false", false}, {"t", true}, {"f", false}};
    for (const auto &[base, expected] : spellings) {
        for (const auto mask : std::views::indices(std::size_t{1} << base.size())) {
            auto value = base;
            for (const auto i : std::views::indices(value.size()))
                if (mask & (std::size_t{1} << i))
                    value[i] = static_cast<char>(value[i] - 'a' + 'A');
            parse_test::success(Bool{expected}, {"app", value});
        }
    }
    parse_test::success(Bool{false}, {"app", "0"});
    parse_test::success(Bool{true}, {"app", "1"});
}
TEST_CASE("positional bool rejects other words", "[parse][boolean]") {
    using namespace diagnostic_test;
    diagnostic<Bool>({"app", ""}, rejected(at(1, ""), clap::scan_error{clap::scan_error::end_of_input}), {"'VALUE'"});
    constexpr std::string_view invalid[]{"yes", "no", "on", "off", "2", "true ", "tru"};
    for (auto text : invalid)
        diagnostic<Bool>({"app", text}, rejected(at(1, text)), {"'VALUE'"});
}
TEST_CASE("char means exactly one byte", "[parse][char]") {
    parse_test::success(Char{'x'}, {"app", "x"});
    parse_test::success(Char{' '}, {"app", " "});
    const std::string high(1, static_cast<char>(0xff));
    parse_test::success(Char{high[0]}, {"app", high});
    using namespace diagnostic_test;
    diagnostic<Char>({"app", ""}, rejected(at(1, ""), clap::scan_error{clap::scan_error::end_of_input}), {"'VALUE'"});
    constexpr std::string_view wide[]{"ab", "é"};
    for (auto text : wide) {
        CAPTURE(text);
        const auto scanned = clap::scanner<char>::scan(text);
        REQUIRE_FALSE(scanned);
        CHECK(scanned.error().code() == clap::scan_error::invalid_scanned_value);
        CHECK(std::string_view{scanned.error().msg()} == "Expected exactly one byte");
        parse_test::error<Char>({"app", text}, clap::parse_errc::invalid_value, 1, "'VALUE'");
    }
}
