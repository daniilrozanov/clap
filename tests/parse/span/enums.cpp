#include "../support.hpp"
#include <optional>

namespace {
enum class Format {
    Text,
    Json[[= clap::enum_name("json")]]
};
struct Args {
    [[= clap::long_arg]] std::optional<Format> format;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("span enum aliases match argv conversion", "[parse][stage10][span]") {
    parse_test::equivalent(Args{Format::Json}, {"app", "--format", "json"});
    parse_test::equivalent_error<Args>({"app", "--format", "Json"}, clap::parse_errc::invalid_value,
                                       2, "format");
}
