#include "../support.hpp"
namespace {
struct Args {
    std::string first;
    [[ = clap::long_arg("output"), = clap::short_arg('o') ]] std::string output;
    std::string second;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("named value position does not change positional order", "[parse][stage07][mixed]") {
    const Args expected{"a", "out", "b"};
    parse_test::success(expected, {"app", "--output", "out", "a", "b"});
    parse_test::success(expected, {"app", "a", "--output", "out", "b"});
    parse_test::success(expected, {"app", "a", "b", "--output", "out"});
    parse_test::success(expected, {"app", "-o", "out", "a", "b"});
    parse_test::success(expected, {"app", "a", "-o", "out", "b"});
    parse_test::success(expected, {"app", "a", "b", "-o", "out"});
}
TEST_CASE("unknown option is not positional", "[parse][stage07][mixed]") {
    parse_test::error<Args>({"app", "a", "--unknown"}, clap::parse_errc::unknown_option, 2,
                            "unknown");
}

TEST_CASE("named value consumption leaves the next positional slot available",
          "[parse][stage07][mixed]") {
    parse_test::success(Args{"a", "--output", "b"}, {"app", "a", "-o", "--output", "b"});
    struct Numbers {
        [[= clap::long_arg("limit")]] int limit = 0;
        std::string first;
        [[= clap::long_arg("output")]] std::string output = "";
        std::string second;
        bool operator==(const Numbers &) const = default;
    };
    parse_test::success(Numbers{2, "a", "out", "b"},
                        {"app", "--limit", "2", "a", "--output", "out", "b"});
    parse_test::error<Numbers>({"app", "a", "--limit", "bad", "b"}, clap::parse_errc::invalid_value,
                               3, "limit");
}
