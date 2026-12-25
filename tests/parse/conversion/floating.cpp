#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <charconv>
#include <cmath>
#include <format>
#include <limits>
#include <system_error>
#include <utility>

namespace {
template <typename T>
struct Args {
    T value;
    bool operator==(const Args &) const = default;
};

template <typename T>
std::string decimal(T value) {
    return std::format("{:.{}g}", value, std::numeric_limits<T>::max_digits10);
}

template <typename T>
void check_value(std::string_view text, T expected) {
    parse_test::inspect<Args<T>>({"app", "--", text}, [&](const auto &actual) {
        CHECK(actual.value == expected);
        CHECK(std::signbit(actual.value) == std::signbit(expected));
    });
}

template <typename T>
void check_signs(const std::string &text, T expected) {
    check_value(text, expected);
    check_value("+" + text, expected);
    check_value("-" + text, -expected);
}

template <typename T>
void check_subnormal(std::string_view text) {
    CAPTURE(text);
    auto digits = text;
    if (digits.starts_with('+'))
        digits.remove_prefix(1);
    T expected{};
    const auto result = std::from_chars(digits.data(), digits.data() + digits.size(), expected);
    REQUIRE(result.ptr == digits.data() + digits.size());
    if (result.ec == std::errc{}) {
        check_value(text, expected);
        return;
    }
    REQUIRE(result.ec == std::errc::result_out_of_range);
    parse_test::error<Args<T>>({"app", "--", text}, clap::parse_errc::invalid_value, 2, "'VALUE'");
}
} // namespace

TEMPLATE_TEST_CASE("floating conversion accepts decimal notation", "[parse][floating]", float, double, long double) {
    using T = TestType;
    STATIC_REQUIRE(noexcept(clap::scanner<T>::scan(std::string_view{})));
    parse_test::success(Args<T>{1.5}, {"app", "1.5"});
    parse_test::success(Args<T>{0.5}, {"app", ".5"});
    parse_test::success(Args<T>{1}, {"app", "1."});
    parse_test::success(Args<T>{1000}, {"app", "1e3"});
    parse_test::success(Args<T>{-0.125}, {"app", "--", "-1.25e-1"});
    parse_test::success(Args<T>{1000}, {"app", "1E+3"});
    parse_test::success(Args<T>{1.5}, {"app", "+1.5"});
    parse_test::success(Args<T>{0.5}, {"app", "+.5"});
    parse_test::success(Args<T>{1000}, {"app", "+1E+3"});
}

TEMPLATE_TEST_CASE("floating conversion rejects nondecimal and incomplete values", "[parse][floating]", float, double,
                   long double) {
    constexpr std::string_view invalid_values[]{
        " 1",  "1 ",  "\t1", "1\n", "0x1p2", "-0x1p2", "+0x1p2", "inf", "-inf", "+inf", "nan", "-nan", "+nan",
        "NaN", "INF", "1_0", "1'0", "1,5",   "1e",     "1e+",    "1e-", ".",    "+",    "+-1", "++1"};
    for (const auto text : invalid_values)
        parse_test::error<Args<TestType>>({"app", "--", text}, clap::parse_errc::invalid_value, 2, "'VALUE'");
}

TEMPLATE_TEST_CASE("floating errors distinguish syntax and signed range failures", "[parse][floating]", float, double,
                   long double) {
    using code = enum clap::scan_error::code;
    const std::string large(std::numeric_limits<TestType>::max_exponent10 + 3, '9');
    const std::string small =
        "0." +
        std::string(-std::numeric_limits<TestType>::min_exponent10 + std::numeric_limits<TestType>::digits10 + 3, '0') +
        "1";
    const std::pair<std::string, code> failures[]{
        {"", code::end_of_input},
        {"1x", code::invalid_scanned_value},
        {"1e999999", code::value_positive_overflow},
        {"-1e999999", code::value_negative_overflow},
        {"+1e999999", code::value_positive_overflow},
        {"1e-999999", code::value_positive_underflow},
        {"-1e-999999", code::value_negative_underflow},
        {"+1e-999999", code::value_positive_underflow},
        {"1e999999999999999999999999999999999999", code::value_positive_overflow},
        {"1e-999999999999999999999999999999999999", code::value_positive_underflow},
        {large, code::value_positive_overflow},
        {large + "e-1", code::value_positive_overflow},
        {small, code::value_positive_underflow},
        {small + "e+1", code::value_positive_underflow},
        {".1e999999", code::value_positive_overflow},
        {".1e-999999", code::value_positive_underflow},
    };
    for (const auto &[text, expected] : failures) {
        CAPTURE(text);
        parse_test::error<Args<TestType>>({"app", "--", text}, clap::parse_errc::invalid_value, 2, "'VALUE'");
        const auto result = clap::scanner<TestType>::scan(text);
        REQUIRE_FALSE(result);
        CHECK(result.error().code() == expected);
    }
}

TEMPLATE_TEST_CASE("floating conversion retains the receiver range", "[parse][floating]", float, double, long double) {
    using T = TestType;
    const T expected = std::ldexp(T{1}, std::numeric_limits<T>::max_exponent - 2);
    parse_test::success(Args<T>{expected}, {"app", decimal(expected)});
    parse_test::error<Args<T>>({"app", "1e" + std::to_string(std::numeric_limits<T>::max_exponent10 + 2)},
                               clap::parse_errc::invalid_value, 1, "'VALUE'");
}

TEST_CASE("long double conversion retains precision beyond double", "[parse][floating]") {
    if constexpr (std::numeric_limits<long double>::digits > std::numeric_limits<double>::digits) {
        const auto expected = 1.0L + std::ldexp(1.0L, -std::numeric_limits<double>::digits);
        parse_test::success(Args<long double>{expected}, {"app", decimal(expected)});
    } else {
        SKIP("long double has no additional precision on this platform");
    }
}

TEMPLATE_TEST_CASE("floating boundaries follow from_chars range and preserve signed zero", "[parse][floating]", float,
                   double, long double) {
    using T = TestType;
    using limits = std::numeric_limits<T>;
    const std::string zeros[]{"0", "0.0", "0e999999", "0e-999999"};
    for (const auto &text : zeros)
        check_signs(text, T{0});

    const T normal[]{T{1}, limits::min(), limits::max(), std::nextafter(limits::max(), T{0}),
                     std::nextafter(limits::min(), limits::max())};
    for (const auto value : normal)
        check_signs(decimal(value), value);

    if constexpr (limits::has_denorm == std::denorm_present) {
        const T subnormal[]{limits::denorm_min(), std::nextafter(limits::denorm_min(), T{1}),
                            std::nextafter(limits::min(), T{0})};
        for (const auto value : subnormal) {
            const auto text = decimal(value);
            check_subnormal<T>(text);
            check_subnormal<T>("+" + text);
            check_subnormal<T>("-" + text);
        }
    }
}

TEMPLATE_TEST_CASE("floating halfway boundaries round to the nearest even value", "[parse][floating]", float, double,
                   long double) {
    using T = TestType;
    constexpr int precision = std::numeric_limits<T>::digits;
    // The midpoint 1 + 2^-precision cannot be represented in T. Add the one in decimal instead.
    auto halfway = std::format("{:.{}f}", std::ldexp(T{1}, -precision), precision);
    halfway.front() = '1';
    auto below = halfway;
    --below.back();
    auto above = halfway;
    ++above.back();
    check_signs(below, T{1});
    check_signs(halfway, T{1});
    check_signs(above, std::nextafter(T{1}, T{2}));
}
