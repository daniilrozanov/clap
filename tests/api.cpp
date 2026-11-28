#include <clap/clap.h>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <concepts>
#include <stdexcept>
#include <utility>

#include "api_fixture.hpp"

namespace {

constexpr clap::settings options{
    .on_repeat = clap::repeat_policy::error,
    .negative_names = true,
    .help_names = {clap::short_arg('H'), clap::long_arg("usage")},
    .version = "app 1.2.3",
    .version_names = {clap::short_arg('V'), clap::long_arg("version")},
};

// clang-format off
struct Args {
    [[=clap::long_arg]] int value = 7;
    [[=clap::short_arg('v'), =clap::count]] unsigned verbosity = 9;
    [[=clap::long_arg]] bool color = true;
    [[=clap::long_arg]] std::optional<int> limit = 10;
    [[=clap::long_arg]] std::vector<int> values = {1, 2};
    std::string input;
    [[=clap::remainder]] std::vector<std::string> tail = {"discarded"};

    Args &operator=(const Args &) = delete;
};
// clang-format on

static_assert(
    std::same_as<clap::parse_result<Args>,
                 std::expected<std::variant<Args, clap::help_request, clap::version_request>,
                               clap::parse_error>>);
static_assert(std::same_as<decltype(clap::parse<Args>(0, nullptr)), clap::parse_result<Args>>);
static_assert(std::same_as<decltype(clap::parse<Args>(std::span<const std::string_view>{})),
                           clap::parse_result<Args>>);
static_assert(!noexcept(clap::parse<Args>(0, nullptr)));

template <clap::settings Settings>
struct configured {
    static constexpr auto value = Settings;
};

static_assert(configured<options>::value.help_names.size == 2);

int initialized = 0;
int default_value() { return ++initialized; }

// clang-format off
struct Initialized {
    [[=clap::long_arg]] int value = default_value();
    [[=clap::long_arg]] unsigned threads = 4;
    [[=clap::long_arg]] unsigned queue = threads * 2;
};

struct Throwing {
    [[=clap::long_arg]] int value = []() -> int { throw std::runtime_error("initializer"); }();
};
// clang-format on

} // namespace

TEST_CASE("settings are structural and own compile-time data", "[api][settings]") {
    CHECK(options.help);
    CHECK(options.negative_names);
    CHECK(options.on_repeat == clap::repeat_policy::error);
    CHECK(options.help_names.data[0].short_name == 'H');
    CHECK(options.help_names.data[1].long_name.view() == "usage");
    CHECK(options.version.configured);
    CHECK(options.version.value.view() == "app 1.2.3");
    CHECK(clap::settings{}.help_names.size == 2);
    CHECK_FALSE(clap::settings{}.version.configured);
    CHECK(clap::settings{}.version_names.size == 1);
    CHECK_FALSE(clap::settings{}.version_names.data[0].is_short);
    CHECK(clap::settings{}.version_names.data[0].long_name.view() == "version");
    constexpr clap::settings empty_version{.version = ""};
    CHECK(empty_version.version.configured);
    CHECK(empty_version.version.value.view().empty());
}

TEST_CASE("parse is a schema-validating initialization stub", "[api][stub]") {
    std::array<std::string_view, 3> tokens{"--value", "99", "--help"};
    auto result = clap::parse<Args, options>(tokens);
    REQUIRE(result);
    REQUIRE(std::holds_alternative<Args>(*result));
    const auto &args = std::get<Args>(*result);
    CHECK(args.value == 7);
    CHECK(args.verbosity == 0);
    CHECK(args.color);
    CHECK(args.limit == 10);
    CHECK(args.values == std::vector<int>{1, 2});
    CHECK(args.input.empty());
    CHECK(args.tail.empty());
    CHECK(tokens[0] == "--value");

    char executable[] = "app";
    char option[] = "--value=99";
    char *argv[] = {executable, option, nullptr};
    auto from_argv = clap::parse<Args>(2, argv);
    REQUIRE(from_argv);
    CHECK(std::get<Args>(*from_argv).value == 7);
}

TEST_CASE("stub runs initializers and propagates exceptions", "[api][initialization]") {
    initialized = 0;
    const std::string_view tokens[] = {"--threads", "8"};
    auto result = clap::parse<Initialized>(tokens);
    REQUIRE(result);
    CHECK(initialized == 1);
    CHECK(std::get<Initialized>(*result).value == 1);
    CHECK(std::get<Initialized>(*result).threads == 4);
    CHECK(std::get<Initialized>(*result).queue == 8);
    CHECK_THROWS_AS(clap::parse<Throwing>(std::span<const std::string_view>{}), std::runtime_error);
}

TEST_CASE("stub resets constructed command storage without selecting a command", "[api][stub]") {
    // clang-format off
    struct Child {
        [[=clap::long_arg, =clap::count]] int counter = default_value();
        std::string image;
        [[=clap::remainder]] std::vector<std::string> tail = {"discarded"};
    };
    struct Required { [[=clap::subcommand]] std::variant<Child> command; };
    struct Optional { [[=clap::subcommand]] std::variant<std::monostate, Child> command; };
    // clang-format on
    initialized = 0;
    auto result = clap::parse<Required>(std::span<const std::string_view>{});
    REQUIRE(result);
    const auto &child = std::get<Child>(std::get<Required>(*result).command);
    CHECK(initialized == 1);
    CHECK(child.counter == 0);
    CHECK(child.tail.empty());
    initialized = 0;
    auto optional = clap::parse<Optional>(std::span<const std::string_view>{});
    REQUIRE(optional);
    CHECK(std::holds_alternative<std::monostate>(std::get<Optional>(*optional).command));
    CHECK(initialized == 0);
}

TEST_CASE("annotation and settings storage works across translation units", "[api][odr]") {
    auto here =
        clap::parse<api_fixture::Args, api_fixture::options>(std::span<const std::string_view>{});
    auto elsewhere = api_fixture::parse_elsewhere();
    REQUIRE(here);
    REQUIRE(elsewhere);
    CHECK(std::get<api_fixture::Args>(*here).value == 7);
    CHECK(std::get<api_fixture::Args>(*elsewhere).value == 7);
}
