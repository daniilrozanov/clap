#include "../support.hpp"
#include <array>
#include <concepts>
#include <span>

namespace {
struct Empty {};
static_assert(std::same_as<decltype(clap::parse<Empty>(std::span<const std::string_view>{})),
                           clap::parse_result<Empty>>);
} // namespace
TEST_CASE("empty span has no executable token", "[parse][stage01][span]") {
    auto result = clap::parse<Empty>(std::span<const std::string_view>{});
    REQUIRE(result);
    CHECK(std::holds_alternative<Empty>(*result));
}
