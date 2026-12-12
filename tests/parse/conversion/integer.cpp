#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <limits>
#include <ranges>
#include <type_traits>
#include <typeinfo>

namespace {
template <typename T>
struct Args {
    T value;
    bool operator==(const Args &) const = default;
};
std::string increment_decimal(std::string text) {
    for (const auto i : std::views::indices(text.size()) | std::views::reverse) {
        if (text[i] != '9') {
            ++text[i];
            return text;
        }
        text[i] = '0';
    }
    return "1" + text;
}
template <typename T>
std::string decimal(T value) {
    if constexpr (std::is_signed_v<T>)
        return std::to_string(static_cast<long long>(value));
    else
        return std::to_string(static_cast<unsigned long long>(value));
}
} // namespace

TEMPLATE_TEST_CASE("integer conversion checks both type boundaries", "[parse][integer]", signed char, unsigned char,
                   short, unsigned short, int, unsigned int, long, unsigned long, long long, unsigned long long) {
    using T = TestType;
    const auto low = decimal(std::numeric_limits<T>::min());
    const auto high = decimal(std::numeric_limits<T>::max());
    const auto below = std::is_signed_v<T> ? "-" + increment_decimal(low.substr(1)) : "-1";
    const auto above = increment_decimal(high);
    INFO("type: " << typeid(T).name());
    SECTION("minimum") { parse_test::success(Args<T>{std::numeric_limits<T>::min()}, {"app", "--", low}); }
    SECTION("maximum") { parse_test::success(Args<T>{std::numeric_limits<T>::max()}, {"app", high}); }
    SECTION("below minimum") {
        parse_test::error<Args<T>>({"app", "--", below}, clap::parse_errc::invalid_value, 2, "value");
        const auto scanned = clap::scanner<T>::scan(below);
        REQUIRE_FALSE(scanned);
        CHECK(scanned.error().code() == (std::is_signed_v<T> ? clap::scan_error::value_negative_overflow
                                                             : clap::scan_error::invalid_scanned_value));
    }
    SECTION("above maximum") {
        parse_test::error<Args<T>>({"app", above}, clap::parse_errc::invalid_value, 1, "value");
        const auto scanned = clap::scanner<T>::scan(above);
        REQUIRE_FALSE(scanned);
        CHECK(scanned.error().code() == clap::scan_error::value_positive_overflow);
    }
}

TEST_CASE("integers use complete decimal input", "[parse][integer]") {
    parse_test::success(Args<int>{10}, {"app", "010"});
    parse_test::success(Args<int>{10}, {"app", "+10"});
    parse_test::success(Args<int>{0}, {"app", "--", "-0"});
    for (const auto text : {"", "12x", " 12", "12 ", "0x10", "0b10", "1_0", "1'0", "1e2", "+", "++1", "1.0"}) {
        INFO("value: " << text);
        parse_test::error<Args<int>>({"app", text}, clap::parse_errc::invalid_value, 1, "value");
        const auto scanned = clap::scanner<int>::scan(text);
        REQUIRE_FALSE(scanned);
        CHECK(scanned.error().code() == (std::string_view{text}.empty() ? clap::scan_error::end_of_input
                                                                        : clap::scan_error::invalid_scanned_value));
    }
    parse_test::error<Args<unsigned>>({"app", "--", "-0"}, clap::parse_errc::invalid_value, 2, "value");
}
