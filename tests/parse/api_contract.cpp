#include "support.hpp"
#include <concepts>
#include <expected>

namespace {
struct Empty {
    bool operator==(const Empty &) const = default;
};
static_assert(std::same_as<clap::parse_result<Empty>,
                           std::expected<std::variant<Empty, clap::help_request>, clap::parse_error<Empty>>>);
static_assert(std::same_as<decltype(clap::parse<Empty>(1, static_cast<char **>(nullptr))), clap::parse_result<Empty>>);
constexpr clap::default_help compact{.options = {.usage = clap::usage::compact}};
constexpr clap::settings disabled{.help = false};
constexpr clap::settings semicolon{.delimiter = ";"};
static_assert(std::same_as<decltype(clap::parse<Empty, disabled>(0, nullptr)), clap::parse_result<Empty, disabled>>);
static_assert(
    std::same_as<decltype(clap::parse<Empty, semicolon, compact>(0, nullptr)), clap::parse_result<Empty, semicolon>>);
static_assert(std::same_as<clap::parse_result<Empty, semicolon>::error_type, clap::parse_error<Empty, semicolon>>);
static_assert(noexcept(clap::parse<Empty>(1, static_cast<char **>(nullptr))));
} // namespace

TEST_CASE("argv skips executable even when it looks like help", "[parse][api]") {
    constexpr const char *names[]{"app", "--help", "-h", "--unknown"};
    for (auto name : names) {
        INFO("argv[0]: " << name);
        parse_test::success(Empty{}, {name});
    }
}
