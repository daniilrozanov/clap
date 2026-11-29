#include "../support.hpp"
#include <optional>
namespace {
struct Args {
    [[= clap::long_arg("value")]] std::optional<std::string> value = "default";
    [[ = clap::long_arg("color"), = clap::long_arg("no-color", false) ]] std::optional<bool> color =
        std::nullopt;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("optional named fields preserve or replace initializers", "[parse][stage08][optional]") {
    parse_test::success(Args{"default", std::nullopt}, {"app"});
    parse_test::success(Args{"", std::nullopt}, {"app", "--value="});
    parse_test::success(Args{"text", std::nullopt}, {"app", "--value", "text"});
    parse_test::success(Args{"default", true}, {"app", "--color"});
    parse_test::success(Args{"default", false}, {"app", "--no-color"});
}
