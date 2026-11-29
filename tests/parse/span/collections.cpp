#include "../support.hpp"
#include <vector>

namespace {
struct Args {
    std::vector<int> positions;
    [[= clap::long_arg]] std::vector<std::string> include = {"default"};
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("span collections share allocation and default replacement", "[parse][stage09][span]") {
    parse_test::equivalent(Args{{1, 2}, {"a", "b"}},
                           {"app", "1", "--include", "a", "2", "--include=b"});
    parse_test::equivalent(Args{{}, {"default"}}, {"app"});
    parse_test::equivalent_error<Args>({"app", "1", "bad", "2"}, clap::parse_errc::invalid_value, 2,
                                       "positions");
}
