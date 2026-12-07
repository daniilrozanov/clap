#include "../support.hpp"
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
    parse_test::success<Raw, clap::settings{.delimiter = "::"}>(Raw{{"a::b"}}, {"app", "a::b"});
}

TEST_CASE("raw capture preserves empty long and malformed-looking values", "[parse][remainder]") {
    const std::string long_value(300, 'x');
    parse_test::success(Raw{{"--x=a=b", "-10file", "", long_value}}, {"app", "--x=a=b", "-10file", "", long_value});
    parse_test::success(Raw{{}}, {"app"});
}

TEST_CASE("raw activation follows the positional prefix not a delimiter", "[parse][remainder]") {
    struct Named {
        [[= clap::long_arg("name")]] std::string name = "";
        std::string image;
        [[= clap::remainder]] std::vector<std::string> tail;
        bool operator==(const Named &) const = default;
    };
    parse_test::success(Named{"demo", "image", {"--name", "other"}},
                        {"app", "--name", "demo", "image", "--name", "other"});
    parse_test::success(Named{"--", "image", {"--"}}, {"app", "--name", "--", "image", "--"});
}

TEST_CASE("raw strings survive input destruction", "[parse][remainder]") {
    auto result = [] {
        parse_test::argv_input input{"app", "image", std::string(300, 'x')};
        return clap::parse<Args>(input.argc(), input.argv());
    }();
    REQUIRE(result);
    REQUIRE(std::holds_alternative<Args>(*result));
    CHECK(std::get<Args>(*result).image == "image");
    CHECK(std::get<Args>(*result).tail == std::vector<std::string>{std::string(300, 'x')});
}
