#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
namespace {
template <typename T>
struct Args {
    T value;
    bool operator==(const Args &) const = default;
};
} // namespace
TEMPLATE_TEST_CASE("floating conversion accepts decimal notation", "[parse][stage03][floating]",
                   float, double, long double) {
    using T = TestType;
    parse_test::success(Args<T>{static_cast<T>(1.5)}, {"app", "1.5"});
    parse_test::success(Args<T>{static_cast<T>(0.5)}, {"app", ".5"});
    parse_test::success(Args<T>{static_cast<T>(1)}, {"app", "1."});
    parse_test::success(Args<T>{static_cast<T>(1000)}, {"app", "1e3"});
    parse_test::success(Args<T>{static_cast<T>(-0.125L)}, {"app", "-1.25e-1"});
    parse_test::success(Args<T>{static_cast<T>(1000)}, {"app", "1E+3"});
}

TEMPLATE_TEST_CASE("floating conversion rejects nondecimal and incomplete values",
                   "[parse][stage03][floating]", float, double, long double) {
    for (const auto text : {"", "1x", " 1", "1 ", "0x1p2", "inf", "nan", "1_0", "1'0", "1,5", "1e",
                            ".", "1e999999"}) {
        INFO("value: " << text);
        parse_test::error<Args<TestType>>({"app", text}, clap::parse_errc::invalid_value, 1,
                                          "value");
    }
}

TEMPLATE_TEST_CASE("floating conversion retains the receiver range", "[parse][stage03][floating]",
                   float, double, long double) {
    using T = TestType;
    const T expected = std::ldexp(T{1}, std::numeric_limits<T>::max_exponent - 2);
    std::ostringstream text;
    text.imbue(std::locale::classic());
    text << std::setprecision(std::numeric_limits<T>::max_digits10) << expected;
    parse_test::success(Args<T>{expected}, {"app", text.str()});
    parse_test::error<Args<T>>(
        {"app", "1e" + std::to_string(std::numeric_limits<T>::max_exponent10 + 2)},
        clap::parse_errc::invalid_value, 1, "value");
}

TEST_CASE("long double conversion retains precision beyond double", "[parse][stage03][floating]") {
    if constexpr (std::numeric_limits<long double>::digits > std::numeric_limits<double>::digits) {
        const auto expected = 1.0L + std::ldexp(1.0L, -std::numeric_limits<double>::digits);
        std::ostringstream text;
        text.imbue(std::locale::classic());
        text << std::setprecision(std::numeric_limits<long double>::max_digits10) << expected;
        parse_test::success(Args<long double>{expected}, {"app", text.str()});
    } else {
        SKIP("long double has no additional precision on this platform");
    }
}
