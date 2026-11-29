#include "../support.hpp"
#include <catch2/catch_template_test_macros.hpp>
#include <optional>
#include <type_traits>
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

TEST_CASE("CLI assignment does not recalculate dependent defaults", "[parse][stage08][optional]") {
    struct Defaults {
        [[= clap::long_arg]] unsigned threads = 4;
        [[= clap::long_arg]] unsigned queue = threads * 2;
        bool operator==(const Defaults &) const = default;
    };
    parse_test::success(Defaults{8, 8}, {"app", "--threads", "8"});
}

TEST_CASE("explicit empty defaults differ from implicit initialization",
          "[parse][stage08][optional]") {
    struct Required {
        [[= clap::long_arg]] std::string value;
    };
    struct Defaulted {
        [[= clap::long_arg]] std::string value = "";
    };
    parse_test::error<Required>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt,
                                "value");
    parse_test::inspect<Defaulted>({"app"},
                                   [](const auto &actual) { CHECK(actual.value.empty()); });
}

TEST_CASE("optional absence preserves either nullopt or a value", "[parse][stage08][optional]") {
    struct Defaults {
        [[= clap::long_arg]] std::optional<int> absent;
        [[= clap::long_arg]] std::optional<int> empty = std::nullopt;
        [[= clap::long_arg]] std::optional<int> preset = 7;
        bool operator==(const Defaults &) const = default;
    };
    parse_test::success(Defaults{std::nullopt, std::nullopt, 7}, {"app"});
    parse_test::success(Defaults{1, 2, 3},
                        {"app", "--absent", "1", "--empty", "2", "--preset", "3"});
}

TEMPLATE_TEST_CASE("named optional supports every builtin value receiver",
                   "[parse][stage08][optional]", short, unsigned short, int, unsigned, long,
                   unsigned long, long long, unsigned long long, signed char, unsigned char, float,
                   double, long double, char, bool, std::string) {
    using T = TestType;
    struct Optional {
        [[= clap::long_arg]] std::optional<T> value;
        bool operator==(const Optional &) const = default;
    };
    parse_test::success(Optional{std::nullopt}, {"app"});
    if constexpr (std::is_same_v<T, bool>)
        parse_test::success(Optional{true}, {"app", "--value"});
    else {
        const T expected = [] {
            if constexpr (std::is_same_v<T, std::string>)
                return T("1");
            else if constexpr (std::is_same_v<T, char>)
                return T('1');
            else
                return T(1);
        }();
        parse_test::success(Optional{expected}, {"app", "--value", "1"});
    }
}
