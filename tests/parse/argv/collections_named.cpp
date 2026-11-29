#include "../support.hpp"
#include <vector>
namespace {
struct Args {
    [[ = clap::long_arg("include"), = clap::long_arg("inc") ]] std::vector<std::string> include = {
        "default"};
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("named collections replace defaults then accumulate", "[parse][stage09][collection]") {
    parse_test::success(Args{{"default"}}, {"app"});
    parse_test::success(Args{{""}}, {"app", "--include", ""});
    parse_test::success(Args{{"a", "b"}}, {"app", "--include", "a", "--inc=b"});
    parse_test::success(Args{{"a,b"}}, {"app", "--include", "a,b"});
}
TEST_CASE("named collections consume one value", "[parse][stage09][collection]") {
    parse_test::error<Args>({"app", "--include", "a", "extra"},
                            clap::parse_errc::unexpected_argument, 3, "extra");
}
