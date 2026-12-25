#include <clap/clap.h>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <concepts>
#include <format>
#include <stdexcept>
#include <string_view>
#include <utility>

#include "api_fixture.hpp"

namespace {

constexpr clap::settings options{
    .on_repeat = clap::repeat_policy::error,
    .negative_names = true,
    .help_names = {clap::short_arg('H'), clap::long_arg("usage")},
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

static_assert(std::same_as<clap::parse_result<Args>,
                           std::expected<std::variant<Args, clap::help_request>, clap::parse_error<Args>>>);
static_assert(std::same_as<decltype(clap::parse<Args>(0, nullptr)), clap::parse_result<Args>>);
static_assert(!noexcept(clap::parse<Args>(0, nullptr)));

template <clap::settings Settings>
struct configured {
    static constexpr auto value = Settings;
};

static_assert(configured<options>::value.help_names.size == 2);

} // namespace

TEST_CASE("annotation factories reject invalid arguments", "[api][annotations]") {
    using heading = decltype(clap::help_heading);
    STATIC_REQUIRE_FALSE(std::invocable<heading>);
    STATIC_REQUIRE_FALSE(std::invocable<heading, int>);
    STATIC_REQUIRE_FALSE(std::invocable<heading, std::string_view, std::string_view>);
    STATIC_REQUIRE_FALSE(std::invocable<decltype(clap::min_items), const char *>);
}

TEST_CASE("settings are structural and own compile-time data", "[api][settings]") {
    CHECK(options.help);
    CHECK(options.negative_names);
    CHECK(options.on_repeat == clap::repeat_policy::error);
    CHECK(options.help_names.data[0].short_name == 'H');
    CHECK(options.help_names.data[1].long_name.view() == "usage");
    CHECK(clap::settings{}.help_names.size == 2);
}

TEST_CASE("annotation and settings storage works across translation units", "[api][odr]") {
    auto here = clap::parse<api_fixture::Args, api_fixture::options>(0, nullptr);
    auto elsewhere = api_fixture::parse_elsewhere(0, nullptr);
    REQUIRE(here);
    REQUIRE(elsewhere);
    CHECK(std::get<api_fixture::Args>(*here).value == 7);
    CHECK(std::get<api_fixture::Args>(*elsewhere).value == 7);
    const char *tokens[]{"app", "--usage=bad"};
    const auto failure = api_fixture::parse_elsewhere(2, tokens);
    REQUIRE_FALSE(failure);
    CHECK(failure.error().code() == clap::parse_errc::unexpected_value);
    CHECK(failure.error().to_string().contains("'--usage'"));
    CHECK(std::format("error: {:>60}", failure.error()) == std::format("error: {:>60}", failure.error().to_string()));
}
