#include "../support.hpp"
#include <concepts>
#include <expected>
#include <sstream>

namespace {
struct Empty {
    bool operator==(const Empty &) const = default;
};
static_assert(
    std::same_as<clap::parse_result<Empty>,
                 std::expected<std::variant<Empty, clap::help_request, clap::version_request>,
                               clap::parse_error>>);
static_assert(std::same_as<decltype(clap::parse<Empty>(1, static_cast<char **>(nullptr))),
                           clap::parse_result<Empty>>);
static_assert(!noexcept(clap::parse<Empty>(1, static_cast<char **>(nullptr))));
} // namespace

TEST_CASE("argv skips executable even when it looks like help", "[parse][stage01][api]") {
    for (auto name : {"app", "--help", "-h", "--unknown"}) {
        INFO("argv[0]: " << name);
        parse_test::success(Empty{}, {name});
    }
}

TEST_CASE("argv input remains unchanged", "[parse][stage01][api]") {
    parse_test::argv_input input{"--help"};
    auto before = input.storage;
    auto result = clap::parse<Empty>(input.argc(), input.argv());
    REQUIRE(result);
    CHECK(std::holds_alternative<Empty>(*result));
    CHECK(input.storage == before);
}
