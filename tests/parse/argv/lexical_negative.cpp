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
} // namespace
TEST_CASE("negative decimals route to positional receivers", "[parse][stage03][lexical]") {
    for (auto text : {"-10", "-0.5", "-.5", "-1e3", "-9999999999999999999999999"}) {
        INFO("token: " << text);
        parse_test::success(Text{text}, {"app", text});
    }
}
TEST_CASE("negative numeric classification does not retry conversion",
          "[parse][stage03][lexical]") {
    parse_test::error<Number>({"app", "-1e3"}, clap::parse_errc::invalid_value, 1, "value");
    parse_test::error<Text>({"app", "-10file"}, clap::parse_errc::unknown_option, 1, "-10file");
}
