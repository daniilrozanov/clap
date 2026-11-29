#include "../support.hpp"
namespace {
struct Args {
    std::string first;
    [[ = clap::long_arg("quiet"), = clap::short_arg('q') ]] bool quiet = false;
    std::string second;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("flag position does not change positional order", "[parse][stage07][mixed]") {
    const Args expected{"a", true, "b"};
    parse_test::success(expected, {"app", "--quiet", "a", "b"});
    parse_test::success(expected, {"app", "a", "--quiet", "b"});
    parse_test::success(expected, {"app", "a", "b", "--quiet"});
    parse_test::success(expected, {"app", "-q", "a", "b"});
    parse_test::success(expected, {"app", "a", "-q", "b"});
    parse_test::success(expected, {"app", "a", "b", "-q"});
}
