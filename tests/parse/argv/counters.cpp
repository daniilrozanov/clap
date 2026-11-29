#include "../support.hpp"
namespace {
struct Args {
    [[
        = clap::short_arg('v'), = clap::long_arg("verbose"), = clap::long_arg("reset", 0),
        = clap::count
    ]] unsigned count = 9;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("counter aliases execute increment and reset in order", "[parse][stage12][counter]") {
    parse_test::success(Args{0}, {"app"});
    parse_test::success(Args{3}, {"app", "-vv", "--verbose"});
    parse_test::success(Args{1}, {"app", "-vv", "--reset", "-v"});
}
