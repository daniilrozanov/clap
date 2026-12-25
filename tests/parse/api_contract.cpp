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
    for (auto name : names)
        parse_test::success(Empty{}, {name});

    const auto result = clap::parse<Empty>(1, nullptr);
    parse_test::require_result<Empty>(result);
}

TEST_CASE("argv needs only the supplied tokens and stays unchanged", "[parse][api]") {
    struct args {
        [[= clap::long_arg]] int count;
    };
    char token[] = "--count=42";
    char *argv[]{nullptr, token};
    const auto result = clap::parse<args>(2, argv);
    CHECK(parse_test::require_result<args>(result).count == 42);
    CHECK(argv[0] == nullptr);
    CHECK(argv[1] == token);
    CHECK(std::string_view{token} == "--count=42");
}
