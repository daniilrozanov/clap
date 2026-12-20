#include "../support.hpp"
#include <limits>
#include <vector>

namespace {
struct Value {
    [[= clap::long_arg("output")]] std::string output;
    bool operator==(const Value &) const = default;
};
struct Positional {
    std::vector<std::string> values;
    bool operator==(const Positional &) const = default;
};
struct Raw {
    [[= clap::remainder]] std::vector<std::string> values;
    bool operator==(const Raw &) const = default;
};
struct Prefixed {
    std::string image;
    [[= clap::remainder]] std::vector<std::string> values;
    bool operator==(const Prefixed &) const = default;
};
} // namespace

TEST_CASE("help spellings may be ordinary named values", "[parse][modes]") {
    for (auto text : {"--help", "-h"})
        parse_test::success(Value{text}, {"app", "--output", text});
}

TEST_CASE("separator and raw capture suppress help recognition", "[parse][modes]") {
    parse_test::success(Positional{{"--help", "-h"}}, {"app", "--", "--help", "-h"});
    parse_test::success(Raw{{"--help", "-h"}}, {"app", "--help", "-h"});
    parse_test::success(Prefixed{"image", {"--help", "-h"}}, {"app", "image", "--help", "-h"});
}

TEST_CASE("help does not mask repetition or overflow errors", "[parse][modes]") {
    struct Repeat {
        [[ = clap::long_arg("value"), = clap::on_repeat(clap::repeat_policy::error) ]] int value = 0;
    };
    struct Overflow {
        [[ = clap::count, = clap::short_arg('v'),
           = clap::long_arg("max", std::numeric_limits<int>::max()) ]] int value = 0;
    };
    parse_test::error<Repeat>({"app", "--value", "1", "--value", "2", "--help"}, clap::parse_errc::repeated_argument, 3,
                              "value");
    parse_test::error<Overflow>({"app", "--max", "-v", "--help"}, clap::parse_errc::invalid_value, 2, "v");
}
