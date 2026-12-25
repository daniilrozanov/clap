#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <limits>
#include <ranges>
#include <type_traits>

namespace {
template <typename T>
struct Args {
    T value;
    bool operator==(const Args &) const = default;
};
std::string increment_decimal(std::string text) {
    for (auto &digit : text | std::views::reverse) {
        if (digit != '9') {
            ++digit;
            return text;
        }
        digit = '0';
    }
    return "1" + text;
}
} // namespace

TEMPLATE_TEST_CASE("integer conversion checks both type boundaries", "[parse][integer]", signed char, unsigned char,
                   short, unsigned short, int, unsigned int, long, unsigned long, long long, unsigned long long) {
    using T = TestType;
    const auto low = std::to_string(std::numeric_limits<T>::min());
    const auto high = std::to_string(std::numeric_limits<T>::max());
    const auto above = increment_decimal(high);
    SECTION("minimum") { parse_test::success(Args<T>{std::numeric_limits<T>::min()}, {"app", "--", low}); }
    SECTION("maximum") { parse_test::success(Args<T>{std::numeric_limits<T>::max()}, {"app", high}); }
    SECTION("below minimum") {
        const auto below = std::is_signed_v<T> ? "-" + increment_decimal(low.substr(1)) : "-1";
        parse_test::error<Args<T>>({"app", "--", below}, clap::parse_errc::invalid_value, 2, "'VALUE'");
        const auto scanned = clap::scanner<T>::scan(below);
        REQUIRE_FALSE(scanned);
        CHECK(scanned.error().code() == (std::is_signed_v<T> ? clap::scan_error::value_negative_overflow
                                                             : clap::scan_error::invalid_scanned_value));
    }
    SECTION("above maximum") {
        parse_test::error<Args<T>>({"app", above}, clap::parse_errc::invalid_value, 1, "'VALUE'");
        const auto scanned = clap::scanner<T>::scan(above);
        REQUIRE_FALSE(scanned);
        CHECK(scanned.error().code() == clap::scan_error::value_positive_overflow);
    }
    if constexpr (std::is_unsigned_v<T>) {
        SECTION("unsigned plus preserves range and sign validation") {
            parse_test::success(Args<T>{0}, {"app", "+0"});
            parse_test::success(Args<T>{std::numeric_limits<T>::max()}, {"app", "+" + high});
            parse_test::error<Args<T>>({"app", "+" + above}, clap::parse_errc::invalid_value, 1, "'VALUE'");
            parse_test::error<Args<T>>({"app", "+-1"}, clap::parse_errc::invalid_value, 1, "'VALUE'");
        }
    }
}

TEST_CASE("integers use complete decimal input", "[parse][integer]") {
    parse_test::success(Args<int>{10}, {"app", "010"});
    parse_test::success(Args<int>{10}, {"app", "+10"});
    parse_test::success(Args<int>{0}, {"app", "--", "-0"});
    constexpr std::string_view invalid[]{"",    "12x", " 12", "12 ", "0x10", "0b10",
                                         "1_0", "1'0", "1e2", "+",   "++1",  "1.0"};
    for (const auto text : invalid) {
        CAPTURE(text);
        parse_test::error<Args<int>>({"app", text}, clap::parse_errc::invalid_value, 1, "'VALUE'");
        const auto scanned = clap::scanner<int>::scan(text);
        REQUIRE_FALSE(scanned);
        CHECK(scanned.error().code() ==
              (text.empty() ? clap::scan_error::end_of_input : clap::scan_error::invalid_scanned_value));
    }
    parse_test::error<Args<unsigned>>({"app", "--", "-0"}, clap::parse_errc::invalid_value, 2, "'VALUE'");
}
