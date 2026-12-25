#include "../diagnostics/support.hpp"
#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
namespace {
struct Args {
    std::string image;
    [[= clap::remainder]] std::vector<std::string> tail = {"default"};
    bool operator==(const Args &) const = default;
};
struct Raw {
    [[= clap::remainder]] std::vector<std::string> tail = {"default"};
    bool operator==(const Raw &) const = default;
};
} // namespace
TEST_CASE("remainder captures without interpreting tokens", "[parse][remainder]") {
    parse_test::success(Args{"image", {}}, {"app", "image"});
    parse_test::success(Args{"image", {"--", "--help", "a=b", ""}}, {"app", "image", "--", "--help", "a=b", ""});
    parse_test::success(Args{"image", {"--help"}}, {"app", "--", "image", "--help"});
    parse_test::success(Raw{{"--help"}}, {"app", "--help"});
    parse_test::success(Raw{{"a,,b,", ""}}, {"app", "a,,b,", ""});
    parse_test::success<Raw, clap::settings{.delimiter = ":"}>(Raw{{"a::b"}}, {"app", "a::b"});
}

TEST_CASE("raw capture preserves empty long and malformed-looking values", "[parse][remainder]") {
    const std::string long_value(300, 'x');
    parse_test::success(Raw{{"--x=a=b", "-10file", "", long_value}}, {"app", "--x=a=b", "-10file", "", long_value});
    parse_test::success(Raw{{}}, {"app"});
}

TEST_CASE("raw activation follows the positional prefix not a delimiter", "[parse][remainder]") {
    struct flag {
        [[= clap::long_arg]] bool verbose;
        std::string image;
        [[= clap::remainder]] std::vector<std::string> tail;
        bool operator==(const flag &) const = default;
    };
    parse_test::success(flag{true, "image", {}}, {"app", "--verbose", "image"});
    parse_test::success(flag{false, "image", {"--verbose"}}, {"app", "image", "--verbose"});

    struct Named {
        [[ = clap::long_arg("name"), = clap::short_arg('1') ]] std::string name = "";
        std::string image;
        [[= clap::remainder]] std::vector<std::string> tail;
        bool operator==(const Named &) const = default;
    };
    parse_test::success(Named{"demo", "image", {"--name", "other"}},
                        {"app", "--name", "demo", "image", "--name", "other"});
    parse_test::success(Named{"--", "image", {"--"}}, {"app", "--name", "--", "image", "--"});
    parse_test::success(Named{"demo", "image", {"-1", "-10", "-.5", "-1e3"}},
                        {"app", "-1demo", "image", "-1", "-10", "-.5", "-1e3"});
}

TEST_CASE("raw strings survive input destruction", "[parse][remainder]") {
    const auto actual = parse_test::after_input_destruction<Args>({"app", "image", std::string(300, 'x')});
    CHECK(actual.image == "image");
    CHECK(actual.tail == std::vector<std::string>{std::string(300, 'x')});
}

TEST_CASE("remainder converts whole tokens and discards initializer elements", "[parse][remainder]") {
    using namespace diagnostic_test;
    struct args {
        [[= clap::remainder]] std::vector<int> values = {99};
        bool operator==(const args &) const = default;
    };
    constexpr auto maximum = std::numeric_limits<int>::max();
    const auto overflow = std::to_string(maximum + 1u);
    parse_test::success(args{{}}, {"app"});
    parse_test::success(args{{12, -7, 0, maximum}}, {"app", "12", "-7", "0", std::to_string(maximum)});
    diagnostic<args>({"app", "12", overflow},
                     rejected(at(2, overflow), clap::scan_error{clap::scan_error::value_positive_overflow}),
                     {"'VALUES'"});
    constexpr clap::settings options{.delimiter = "2"};
    parse_test::success<args, options>(args{{12, 22}}, {"app", "12", "22"});
    constexpr std::string_view invalid[]{"--help", "--", "-v", "", "1,2"};
    for (auto text : invalid)
        parse_test::error<args, options>({"app", "12", text, "42"}, clap::parse_errc::invalid_value, 2, "'VALUES'");
}

TEST_CASE("remainder string views borrow complete tokens", "[parse][remainder][string_view]") {
    struct args {
        [[= clap::remainder]] std::vector<std::string_view> values = {"default"};
    };
    parse_test::argv_input input{"app", "--help", "--", "a,,b,", ""};
    auto result = clap::parse<args>(input.argc(), input.argv());
    parse_test::require_result<args>(result);
    auto moved = std::move(result);
    const auto &values = parse_test::require_result<args>(moved).values;
    REQUIRE(values == std::vector<std::string_view>{"--help", "--", "a,,b,", ""});
    CHECK(values[0].data() == input.storage[1].data());
    CHECK(values[2].data() == input.storage[3].data());
    CHECK(values[3].data() == input.storage[4].data());
    CHECK(input.storage[3] == "a,,b,");
}
