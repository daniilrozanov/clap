#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <optional>
#include <type_traits>
#include <vector>
namespace {
constexpr clap::settings options{.on_repeat = clap::repeat_policy::error};
struct Args {
    [[ = clap::long_arg("value"), = clap::long_arg("alias"), = clap::short_arg('1') ]] int value = 1;
    bool operator==(const Args &) const = default;
};
struct Override {
    [[ = clap::long_arg("value"), = clap::on_repeat(clap::repeat_policy::last_wins) ]] int value = 1;
    bool operator==(const Override &) const = default;
};
} // namespace
TEST_CASE("repeat policy is shared by aliases", "[parse][policy]") {
    parse_test::success<Args, options>(Args{2}, {"app", "--value", "2"});
    parse_test::error<Args, options>({"app", "--value", "2", "--alias", "3"}, clap::parse_errc::repeated_argument, 3,
                                     "--alias");
    parse_test::error<Args, options>({"app", "--value", "2", "-13"}, clap::parse_errc::repeated_argument, 3, "-1");
    parse_test::error<Args, options>({"app", "-12", "--alias", "3"}, clap::parse_errc::repeated_argument, 2, "--alias");
    parse_test::success(Args{3}, {"app", "--value", "2", "-13"});
    parse_test::success(Args{3}, {"app", "-12", "--alias", "3"});
}
TEST_CASE("field policy overrides global repeat policy", "[parse][policy]") {
    parse_test::success<Override, options>(Override{3}, {"app", "--value", "2", "--value", "3"});
}

TEMPLATE_TEST_CASE("repeat policy resolves global and field settings", "[parse][policy]", std::true_type,
                   std::false_type) {
    constexpr clap::settings global{.on_repeat =
                                        TestType::value ? clap::repeat_policy::error : clap::repeat_policy::last_wins};
    struct Policies {
        [[= clap::long_arg("inherited")]] int inherited = 0;
        [[ = clap::long_arg("allowed"), = clap::on_repeat(clap::repeat_policy::last_wins) ]] int allowed = 0;
        [[ = clap::long_arg("denied"), = clap::on_repeat(clap::repeat_policy::error) ]] int denied = 0;
        bool operator==(const Policies &) const = default;
    };
    SECTION("no override") {
        if constexpr (TestType::value)
            parse_test::error<Policies, global>({"app", "--inherited", "1", "--inherited", "2"},
                                                clap::parse_errc::repeated_argument, 3, "--inherited");
        else
            parse_test::success<Policies, global>(Policies{2, 0, 0}, {"app", "--inherited", "1", "--inherited", "2"});
    }
    SECTION("allow override") {
        parse_test::success<Policies, global>(Policies{0, 2, 0}, {"app", "--allowed", "1", "--allowed", "2"});
    }
    SECTION("reject override") {
        parse_test::error<Policies, global>({"app", "--denied", "1", "--denied", "2"},
                                            clap::parse_errc::repeated_argument, 3, "--denied");
    }
}

TEMPLATE_TEST_CASE("repeat rejection applies to scalar optional and Boolean receivers", "[parse][policy]", int,
                   std::optional<int>, bool, std::optional<bool>) {
    struct Receiver {
        [[
            = clap::long_arg("value"), = clap::long_arg("alias"), = clap::on_repeat(clap::repeat_policy::error)
        ]] TestType value{};
    };
    if constexpr (std::is_same_v<TestType, bool> || std::is_same_v<TestType, std::optional<bool>>) {
        parse_test::error<Receiver>({"app", "--value", "--alias"}, clap::parse_errc::repeated_argument, 2, "--alias");
    } else {
        parse_test::error<Receiver>({"app", "--value", "1", "--alias", "2"}, clap::parse_errc::repeated_argument, 3,
                                    "--alias");
    }
}

TEST_CASE("repeat rejection excludes counter and collection accumulation", "[parse][policy]") {
    struct Accumulate {
        [[ = clap::short_arg('v'), = clap::count ]] int count = 7;
        [[= clap::long_arg("value")]] std::vector<int> values = {9};
        bool operator==(const Accumulate &) const = default;
    };
    parse_test::success<Accumulate, options>(Accumulate{2, {1, 2}}, {"app", "-vv", "--value", "1", "--value", "2"});
}

TEST_CASE("repeat policy does not hide an invalid first occurrence", "[parse][policy]") {
    parse_test::error<Args, options>({"app", "--value", "bad", "--alias", "2"}, clap::parse_errc::invalid_value, 2,
                                     "--value");
}
