#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <optional>
#include <type_traits>
namespace {
constexpr clap::settings enabled{.negative_names = true};
constexpr clap::settings strict{.on_repeat = clap::repeat_policy::error, .negative_names = true};
struct Args {
    [[ = clap::long_arg("color"), = clap::long_arg("colour") ]] bool color = true;
    bool operator==(const Args &) const = default;
};
struct Override {
    [[ = clap::long_arg("color"), = clap::negative_names(false) ]] bool color = true;
    bool operator==(const Override &) const = default;
};
} // namespace
TEST_CASE("negative names are generated only when enabled", "[parse][policy]") {
    parse_test::error<Args>({"app", "--no-color"}, clap::parse_errc::unknown_option, 1, "--no-color");
    parse_test::success<Args, enabled>(Args{false}, {"app", "--no-color"});
    parse_test::success<Args, enabled>(Args{false}, {"app", "--no-colour"});
}
TEST_CASE("field negative names override global policy", "[parse][policy]") {
    parse_test::error<Override, enabled>({"app", "--no-color"}, clap::parse_errc::unknown_option, 1, "--no-color");
}

TEMPLATE_TEST_CASE("negative name policy resolves global and field settings", "[parse][policy]", std::true_type,
                   std::false_type) {
    constexpr clap::settings global{.negative_names = TestType::value};
    struct Policies {
        [[= clap::long_arg("inherited")]] bool inherited = true;
        [[ = clap::long_arg("enabled"), = clap::negative_names(true) ]] bool enabled = true;
        [[ = clap::long_arg("disabled"), = clap::negative_names(false) ]] bool disabled = true;
        bool operator==(const Policies &) const = default;
    };
    SECTION("no override") {
        if constexpr (TestType::value)
            parse_test::success<Policies, global>(Policies{false, true, true}, {"app", "--no-inherited"});
        else
            parse_test::error<Policies, global>({"app", "--no-inherited"}, clap::parse_errc::unknown_option, 1,
                                                "--no-inherited");
    }
    SECTION("enable override") {
        parse_test::success<Policies, global>(Policies{true, false, true}, {"app", "--no-enabled"});
    }
    SECTION("disable override") {
        parse_test::error<Policies, global>({"app", "--no-disabled"}, clap::parse_errc::unknown_option, 1,
                                            "--no-disabled");
    }
}

TEST_CASE("negative generation keeps explicit aliases without guessing actions", "[parse][policy]") {
    struct Names {
        [[
            = clap::short_arg('c'), = clap::short_arg('C', false), = clap::long_arg("color"),
            = clap::long_arg("disable-color", false), = clap::negative_names(false)
        ]] bool color = true;
        [[= clap::long_arg("no-magic")]] bool literal = false;
        bool operator==(const Names &) const = default;
    };
    parse_test::success<Names, enabled>(Names{false, true}, {"app", "-C", "--no-magic"});
    parse_test::success(Names{false, false}, {"app", "--disable-color"});
    struct ShortOnly {
        [[= clap::short_arg('c')]] bool color = false;
    };
    parse_test::error<ShortOnly, enabled>({"app", "-C"}, clap::parse_errc::unknown_option, 1, "-C");
    parse_test::error<ShortOnly, enabled>({"app", "--no-color"}, clap::parse_errc::unknown_option, 1, "--no-color");
    struct Constants {
        [[
            = 7, = clap::long_arg("enable", true), = clap::long_arg("numeric", 1), = clap::long_arg("disable", false),
            = clap::long_arg("zero", 0)
        ]] std::optional<bool>
            color;
        bool operator==(const Constants &) const = default;
    };
    STATIC_REQUIRE(noexcept(clap::parse<Constants, enabled>(0, nullptr)));
    parse_test::success<Constants, enabled>(Constants{true}, {"app", "--enable"});
    parse_test::success<Constants, enabled>(Constants{false}, {"app", "--no-enable"});
    parse_test::success<Constants, enabled>(Constants{true}, {"app", "--numeric"});
    parse_test::success<Constants, enabled>(Constants{false}, {"app", "--disable"});
    parse_test::success<Constants, enabled>(Constants{false}, {"app", "--no-numeric"});
    parse_test::error<Constants, enabled>({"app", "--no-disable"}, clap::parse_errc::unknown_option, 1, "--no-disable");
    parse_test::error<Constants, enabled>({"app", "--no-zero"}, clap::parse_errc::unknown_option, 1, "--no-zero");
    parse_test::error<Constants>({"app", "--no-numeric"}, clap::parse_errc::unknown_option, 1, "--no-numeric");
    const auto text = parse_test::help<Constants, enabled>({"app", "--help"});
    REQUIRE(text);
    CHECK(text->contains("--no-numeric"));
    CHECK_FALSE(text->contains("--no-zero"));
}

TEST_CASE("inverse names use constant-evaluable Boolean conversions", "[parse][policy]") {
    struct preset {
        constexpr operator bool() const noexcept { return true; }
    };
    struct runtime {
        operator bool() const { return true; }
    };
    struct implicit_preset {
        constexpr operator int() const noexcept { return 1; }
        explicit operator bool() const { return true; }
    };
    struct implicit_runtime {
        operator int() const { return 1; }
        explicit constexpr operator bool() const noexcept { return true; }
    };
    struct flags {
        [[
            = clap::long_arg("preset", preset{}), = clap::long_arg("runtime", runtime{}),
            = clap::long_arg("implicit", implicit_preset{}), = clap::long_arg("dynamic", implicit_runtime{})
        ]] bool flag = true;
        bool operator==(const flags &) const = default;
    };
    STATIC_REQUIRE_FALSE(noexcept(clap::parse<flags, enabled>(0, nullptr)));
    parse_test::success<flags, enabled>(flags{false}, {"app", "--no-preset"});
    parse_test::success<flags, enabled>(flags{true}, {"app", "--no-preset", "--runtime"});
    parse_test::error<flags, enabled>({"app", "--no-runtime"}, clap::parse_errc::unknown_option, 1, "--no-runtime");
    parse_test::success<flags, enabled>(flags{false}, {"app", "--no-implicit"});
    parse_test::error<flags, enabled>({"app", "--no-dynamic"}, clap::parse_errc::unknown_option, 1, "--no-dynamic");
}

TEMPLATE_TEST_CASE("generated opposite names share repetition policy", "[parse][policy]", bool, std::optional<bool>) {
    struct Receiver {
        [[ = clap::long_arg("color"), = clap::long_arg("colour"), = clap::long_arg("force", 2) ]] TestType color{};
        bool operator==(const Receiver &) const = default;
    };
    SECTION("last wins") {
        parse_test::success<Receiver, enabled>(Receiver{false}, {"app", "--color", "--no-colour"});
        parse_test::success<Receiver, enabled>(Receiver{false}, {"app", "--colour", "--no-force"});
    }
    SECTION("rejected across opposite aliases") {
        parse_test::error<Receiver, strict>({"app", "--color", "--no-colour"}, clap::parse_errc::repeated_argument, 2,
                                            "--no-colour");
        parse_test::error<Receiver, strict>({"app", "--color", "--no-force"}, clap::parse_errc::repeated_argument, 2,
                                            "--no-force");
    }
}
