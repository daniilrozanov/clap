#include "../support.hpp"
#include <vector>
namespace {
struct Args {
    std::string input;
    [[= clap::long_arg("quiet")]] bool quiet = false;
    std::vector<std::string> extra = {"default"};
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("positional collection preserves defaults until first element",
          "[parse][stage09][collection]") {
    parse_test::success(Args{"a", false, {"default"}}, {"app", "a"});
    parse_test::success(Args{"a", false, {""}}, {"app", "a", ""});
    parse_test::success(Args{"a", true, {"b", "c"}}, {"app", "a", "b", "--quiet", "c"});
}
