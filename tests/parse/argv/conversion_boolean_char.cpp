#include "../support.hpp"
#include <string>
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
TEST_CASE("positional bool accepts all ASCII case variants", "[parse][stage03][boolean]") {
    for (const auto &item : {std::pair{"true", true}, std::pair{"false", false},
                             std::pair{"t", true}, std::pair{"f", false}}) {
        const std::string base = item.first;
        for (std::size_t mask = 0; mask < (std::size_t{1} << base.size()); ++mask) {
            auto value = base;
            for (std::size_t i = 0; i < value.size(); ++i)
                if (mask & (std::size_t{1} << i))
                    value[i] = static_cast<char>(value[i] - 'a' + 'A');
            INFO("spelling: " << value);
            parse_test::success(Bool{item.second}, {"app", value});
        }
    }
    parse_test::success(Bool{false}, {"app", "0"});
    parse_test::success(Bool{true}, {"app", "1"});
}
TEST_CASE("positional bool rejects other words", "[parse][stage03][boolean]") {
    for (auto text : {"", "yes", "no", "on", "off", "2", "true ", "tru"}) {
        INFO("spelling: " << text);
        parse_test::error<Bool>({"app", text}, clap::parse_errc::invalid_value, 1, "value");
    }
}
TEST_CASE("char means exactly one byte", "[parse][stage03][char]") {
    parse_test::success(Char{'x'}, {"app", "x"});
    parse_test::success(Char{' '}, {"app", " "});
    const std::string high(1, static_cast<char>(0xff));
    parse_test::success(Char{high[0]}, {"app", high});
    for (auto text : {"", "ab", "é"}) {
        INFO("value: " << text);
        parse_test::error<Char>({"app", text}, clap::parse_errc::invalid_value, 1, "value");
    }
}
