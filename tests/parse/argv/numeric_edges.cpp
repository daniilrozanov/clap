#include "../support.hpp"

#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>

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
    const auto maximum =
        std::to_string(static_cast<unsigned long long>(std::numeric_limits<T>::max()));
    INFO("unsigned maximum: " << maximum);
    parse_test::equivalent(Number<T>{0}, {"app", "+0"});
    parse_test::equivalent(Number<T>{std::numeric_limits<T>::max()}, {"app", "+" + maximum});
    parse_test::equivalent_error<Number<T>>({"app", "+" + increment_decimal(maximum)},
                                            clap::parse_errc::invalid_value, 1, "value");
    parse_test::equivalent_error<Number<T>>({"app", "+-1"}, clap::parse_errc::invalid_value, 1,
                                            "value");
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
void floating_underflow() {
    INFO("floating precision: " << std::numeric_limits<T>::digits);
    floating_value<T>("1e-999999", T{0});
    floating_value<T>("-1e-999999", -T{0});
    floating_value<T>("0e999999", T{0});
    floating_value<T>("-0e999999", -T{0});
    if constexpr (std::numeric_limits<T>::has_denorm == std::denorm_present) {
        std::ostringstream text;
        text.imbue(std::locale::classic());
        text << std::setprecision(std::numeric_limits<T>::max_digits10)
             << std::numeric_limits<T>::denorm_min();
        floating_value<T>(text.str(), std::numeric_limits<T>::denorm_min());
        floating_value<T>("-" + text.str(), -std::numeric_limits<T>::denorm_min());
    }
}
} // namespace

// These assert the provisional rules, not a final numeric-policy decision.
TEST_CASE("provisional unsigned plus preserves range and sign validation",
          "[parse][stage03][integer][provisional]") {
    unsigned_plus<unsigned char>();
    unsigned_plus<unsigned short>();
    unsigned_plus<unsigned>();
    unsigned_plus<unsigned long>();
    unsigned_plus<unsigned long long>();
}

TEST_CASE("provisional underflow preserves subnormals and signed zero",
          "[parse][stage03][floating][provisional]") {
    floating_underflow<float>();
    floating_underflow<double>();
    floating_underflow<long double>();
}
