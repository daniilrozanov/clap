#include "../support.hpp"
namespace {
struct Args {
    std::string first;
    std::string second;
    [[= clap::long_arg("verbose")]] bool verbose = false;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("separator disables option recognition", "[parse][stage14][separator]") {
    parse_test::success(Args{"--verbose", "--", false}, {"app", "--", "--verbose", "--"});
    parse_test::success(Args{"first", "-x", true}, {"app", "--verbose", "first", "--", "-x"});
}
