#include "../support.hpp"
#include <limits>
#include <vector>

namespace {
constexpr clap::settings options{.version = "v1"};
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

TEST_CASE("terminal spellings may be ordinary named values", "[parse][stage16][modes]") {
    for (auto text : {"--help", "--version"})
        parse_test::success<Value, options>(Value{text}, {"app", "--output", text});
}

TEST_CASE("separator and raw capture suppress terminal recognition", "[parse][stage16][modes]") {
    parse_test::success<Positional, options>(Positional{{"--help", "--version"}},
                                             {"app", "--", "--help", "--version"});
    parse_test::success<Raw, options>(Raw{{"--help", "--version"}}, {"app", "--help", "--version"});
    parse_test::success<Prefixed, options>(Prefixed{"image", {"--help", "--version"}},
                                           {"app", "image", "--help", "--version"});
}

TEST_CASE("terminal requests do not mask repetition or overflow errors",
          "[parse][stage16][modes]") {
    struct Repeat {
        [[ = clap::long_arg("value"), = clap::on_repeat(clap::repeat_policy::error) ]] int value =
            0;
    };
    struct Overflow {
        [[
            = clap::count, = clap::short_arg('v'),
            = clap::long_arg("max", std::numeric_limits<int>::max())
        ]] int value = 0;
    };
    parse_test::error<Repeat, options>({"app", "--value", "1", "--value", "2", "--help"},
                                       clap::parse_errc::repeated_argument, 3, "value");
    parse_test::error<Overflow, options>({"app", "--max", "-v", "--version"},
                                         clap::parse_errc::invalid_value, 2, "v");
}
