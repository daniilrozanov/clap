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
