#include "../support.hpp"
namespace {
struct Text {
    std::string value;
    bool operator==(const Text &) const = default;
};
struct Number {
    int value;
    bool operator==(const Number &) const = default;
};
template <typename T>
struct digit_receiver {
    [[= clap::short_arg('1')]] bool flag;
    T value{};
    bool operator==(const digit_receiver &) const = default;
};
} // namespace
TEST_CASE("negative tokens use option routing regardless of positional receivers", "[parse][lexical]") {
    struct empty {};
    constexpr std::string_view tokens[]{"-1", "-10", "-0", "-0.5", "-.5", "-1e3", "-9999999999999999999999999"};
    for (auto text : tokens) {
        parse_test::error<Text>({"app", text}, clap::parse_errc::unknown_option, 1, text);
        parse_test::error<Number>({"app", text}, clap::parse_errc::unknown_option, 1, text);
        parse_test::error<empty>({"app", text}, clap::parse_errc::unknown_option, 1, text);
    }
}
TEST_CASE("negative positional values require a separator and retain conversion checks", "[parse][lexical]") {
    parse_test::success(Text{"-"}, {"app", "-"});
    parse_test::success(Text{"-1e3"}, {"app", "--", "-1e3"});
    parse_test::success(Number{-10}, {"app", "--", "-10"});
    parse_test::error<Number>({"app", "--", "-1e3"}, clap::parse_errc::invalid_value, 2, "'VALUE'");
    parse_test::error<Number>({"app", "--", "-9999999999999999999999999"}, clap::parse_errc::invalid_value, 2,
                              "'VALUE'");
}

TEST_CASE("malformed negative tokens have no positional fallback", "[parse][lexical]") {
    constexpr std::string_view tokens[]{"-10file", "-1e", "-.x", "-1.2.3"};
    for (auto token : tokens)
        parse_test::error<Text>({"app", token}, clap::parse_errc::unknown_option, 1, token);
}

TEST_CASE("declared digit aliases do not enable positional fallback", "[parse][lexical]") {
    parse_test::success(digit_receiver<int>{true, 0}, {"app", "-1"});
    parse_test::success(digit_receiver<int>{false, -1}, {"app", "--", "-1"});
    constexpr std::string_view tokens[]{"-10", "-1e3", "-.5", "-0", "-1.2.3"};
    for (auto token : tokens) {
        parse_test::error<digit_receiver<int>>({"app", token}, clap::parse_errc::unknown_option, 1, token);
        parse_test::error<digit_receiver<std::string>>({"app", token}, clap::parse_errc::unknown_option, 1, token);
    }
}
