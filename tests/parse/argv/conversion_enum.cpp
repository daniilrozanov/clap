#include "../support.hpp"
namespace {
enum class Format {
    Text,
    Json[[ = clap::enum_name("json"), = clap::enum_name("application/json") ]],
    Yaml[[ = clap::enum_name, = clap::enum_name("yaml") ]]
};
struct Args {
    Format value;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("enum aliases replace or retain identifiers explicitly", "[parse][stage10][enum]") {
    parse_test::success(Args{Format::Text}, {"app", "Text"});
    parse_test::success(Args{Format::Json}, {"app", "json"});
    parse_test::success(Args{Format::Json}, {"app", "application/json"});
    parse_test::success(Args{Format::Yaml}, {"app", "Yaml"});
    parse_test::success(Args{Format::Yaml}, {"app", "yaml"});
}
TEST_CASE("enum lookup is exact and not numeric", "[parse][stage10][enum]") {
    for (auto value : {"Json", "text", "0"}) {
        INFO("value: " << value);
        parse_test::error<Args>({"app", value}, clap::parse_errc::invalid_value, 1, "value");
    }
}
