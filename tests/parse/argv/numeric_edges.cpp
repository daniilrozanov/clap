#include "../support.hpp"

#include <array>
#include <charconv>
#include <cmath>
#include <limits>
#include <system_error>

namespace {
template <typename T>
struct Number {
    T value;
    bool operator==(const Number &) const = default;
};

std::string increment_decimal(std::string text) {
    for (auto i = text.size(); i > 0; --i) {
        if (text[i - 1] != '9') {
            ++text[i - 1];
            return text;
        }
        text[i - 1] = '0';
    }
    return "1" + text;
}

template <typename T>
void unsigned_plus() {
    const auto maximum = std::to_string(static_cast<unsigned long long>(std::numeric_limits<T>::max()));
    INFO("unsigned maximum: " << maximum);
    parse_test::equivalent(Number<T>{0}, {"app", "+0"});
    parse_test::equivalent(Number<T>{std::numeric_limits<T>::max()}, {"app", "+" + maximum});
    parse_test::equivalent_error<Number<T>>({"app", "+" + increment_decimal(maximum)}, clap::parse_errc::invalid_value,
                                            1, "value");
    parse_test::equivalent_error<Number<T>>({"app", "+-1"}, clap::parse_errc::invalid_value, 1, "value");
}

template <typename T>
void floating_value(std::string_view text, T expected) {
    INFO("floating input: " << text);
    auto check = [&](const Number<T> &actual) {
        CHECK(actual.value == expected);
        CHECK(std::signbit(actual.value) == std::signbit(expected));
    };
    parse_test::inspect<Number<T>>({"app", text}, check);
    const std::string_view tokens[]{text};
    auto result = clap::parse<Number<T>>(tokens);
    REQUIRE(result);
    REQUIRE(std::holds_alternative<Number<T>>(*result));
    check(std::get<Number<T>>(*result));
}

template <typename T>
std::string floating_text(T value) {
    std::array<char, 256> buffer;
    const auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, std::chars_format::general,
                                      std::numeric_limits<T>::max_digits10);
    REQUIRE(result.ec == std::errc{});
    return {buffer.data(), result.ptr};
}

template <typename T>
void floating_capability(std::string_view text) {
    auto digits = text;
    if (digits.starts_with('+'))
        digits.remove_prefix(1);
    T expected{};
    const auto result =
        std::from_chars(digits.data(), digits.data() + digits.size(), expected, std::chars_format::general);
    REQUIRE(result.ptr == digits.data() + digits.size());
    if (result.ec == std::errc{})
        floating_value<T>(text, expected);
    else {
        REQUIRE(result.ec == std::errc::result_out_of_range);
        parse_test::equivalent_error<Number<T>>({"app", text}, clap::parse_errc::invalid_value, 1, "value");
    }
}

template <typename T>
void floating_boundaries() {
    INFO("floating precision: " << std::numeric_limits<T>::digits);
    for (const auto text : {"1e-999999", "-1e-999999", "+1e-999999", "1e999999", "-1e999999", "+1e999999"})
        parse_test::equivalent_error<Number<T>>({"app", text}, clap::parse_errc::invalid_value, 1, "value");
    for (const auto text : {"0", "+0", "0.0", "+0.0", "0e999999", "+0e999999", "0e-999999", "+0e-999999"})
        floating_value<T>(text, T{0});
    for (const auto text : {"-0", "-0.0", "-0e999999", "-0e-999999"})
        floating_value<T>(text, -T{0});
    for (const T value : {T{1}, std::numeric_limits<T>::min(), std::numeric_limits<T>::max(),
                          std::nextafter(std::numeric_limits<T>::max(), T{0}),
                          std::nextafter(std::numeric_limits<T>::min(), std::numeric_limits<T>::max())}) {
        const auto text = floating_text(value);
        floating_value<T>(text, value);
        floating_value<T>("+" + text, value);
        floating_value<T>("-" + text, -value);
    }
    if constexpr (std::numeric_limits<T>::has_denorm == std::denorm_present) {
        for (const T value :
             {std::numeric_limits<T>::denorm_min(), std::nextafter(std::numeric_limits<T>::denorm_min(), T{1}),
              std::nextafter(std::numeric_limits<T>::min(), T{0})}) {
            const auto text = floating_text(value);
            floating_capability<T>(text);
            floating_capability<T>("+" + text);
            floating_capability<T>("-" + text);
        }
    }
}

template <typename T>
void floating_halfway() {
    const auto precision = std::numeric_limits<T>::digits;
    std::string fraction(precision, '0');
    fraction.front() = '5';
    for (int power = 1; power < precision; ++power) {
        int remainder = 0;
        for (auto &digit : fraction) {
            const int value = remainder * 10 + digit - '0';
            digit = static_cast<char>('0' + value / 2);
            remainder = value % 2;
        }
    }
    const std::string halfway = "1." + fraction;
    auto below = halfway;
    --below.back();
    auto above = halfway;
    ++above.back();
    const T next = std::nextafter(T{1}, T{2});
    for (const auto &text : {below, halfway}) {
        floating_value<T>(text, T{1});
        floating_value<T>("+" + text, T{1});
        floating_value<T>("-" + text, T{-1});
    }
    floating_value<T>(above, next);
    floating_value<T>("+" + above, next);
    floating_value<T>("-" + above, -next);
}
} // namespace

// These assert the provisional unsigned rules, not a final numeric-policy decision.
TEST_CASE("provisional unsigned plus preserves range and sign validation", "[parse][stage03][integer][provisional]") {
    unsigned_plus<unsigned char>();
    unsigned_plus<unsigned short>();
    unsigned_plus<unsigned>();
    unsigned_plus<unsigned long>();
    unsigned_plus<unsigned long long>();
}

TEST_CASE("floating boundaries follow from_chars range and preserve signed zero", "[parse][stage03][floating]") {
    floating_boundaries<float>();
    floating_boundaries<double>();
    floating_boundaries<long double>();
}

TEST_CASE("floating halfway boundaries round to the nearest even value", "[parse][stage03][floating]") {
    floating_halfway<float>();
    floating_halfway<double>();
    floating_halfway<long double>();
}
