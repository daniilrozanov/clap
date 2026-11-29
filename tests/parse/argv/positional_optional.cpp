#include "../support.hpp"
#include <optional>
namespace {
struct Args {
    std::string source;
    int retries = 3;
    std::optional<std::string> label = std::nullopt;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("optional positionals fill from left to right", "[parse][stage08][optional]") {
    parse_test::success(Args{"source", 3, std::nullopt}, {"app", "source"});
    parse_test::success(Args{"source", 5, std::nullopt}, {"app", "source", "5"});
    parse_test::success(Args{"source", 5, "tag"}, {"app", "source", "5", "tag"});
}
TEST_CASE("default does not allow positional skipping", "[parse][stage08][optional]") {
    parse_test::error<Args>({"app", "source", "tag"}, clap::parse_errc::invalid_value, 2,
                            "retries");
}
