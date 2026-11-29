#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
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
    for (const auto text : {"", "1x", " 1", "0x1p2", "inf", "nan", "1_0", "1e999999"}) {
        INFO("value: " << text);
        parse_test::error<Args<T>>({"app", text}, clap::parse_errc::invalid_value, 1, "value");
    }
}
