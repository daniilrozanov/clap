#include "../support.hpp"

namespace {
struct Args {
    [[ = clap::long_arg, = clap::long_arg("out") ]] std::string output;
    bool operator==(const Args &) const = default;
};
} // namespace

TEST_CASE("long value forms preserve supplied text", "[parse][stage04][long]") {
    SECTION("separate") { parse_test::success(Args{"data"}, {"app", "--output", "data"}); }
    SECTION("attached") { parse_test::success(Args{"data"}, {"app", "--output=data"}); }
    SECTION("empty separate") { parse_test::success(Args{""}, {"app", "--output", ""}); }
    SECTION("empty attached") { parse_test::success(Args{""}, {"app", "--output="}); }
    SECTION("first equals") { parse_test::success(Args{"a=b"}, {"app", "--out=a=b"}); }
    SECTION("option-looking value") { parse_test::success(Args{"--help"}, {"app", "--output", "--help"}); }
}

TEST_CASE("long aliases share last wins", "[parse][stage04][long]") {
    parse_test::success(Args{"second"}, {"app", "--output", "first", "--out", "second"});
}

TEST_CASE("long value consumes one token per occurrence", "[parse][stage04][long]") {
    parse_test::error<Args>({"app", "--output", "a", "extra"}, clap::parse_errc::unexpected_argument, 3, "extra");
}

TEST_CASE("long conversion errors preserve the original value index", "[parse][stage04][long]") {
    struct Number {
        [[= clap::long_arg]] int value;
    };
    SECTION("separate") {
        parse_test::error<Number>({"app", "--value", "bad"}, clap::parse_errc::invalid_value, 2, "value");
    }
    SECTION("attached") {
        parse_test::error<Number>({"app", "--value=bad"}, clap::parse_errc::invalid_value, 1, "value");
    }
    SECTION("later assignment cannot repair earlier input") {
        parse_test::error<Number>({"app", "--value", "bad", "--value", "2"}, clap::parse_errc::invalid_value, 2,
                                  "value");
    }
}

TEST_CASE("long assignments run initializers before updating storage", "[parse][stage04][long]") {
    static int calls = 0;
    calls = 0;
    struct Initialized {
        [[= clap::long_arg]] int value = ++calls;
    };
    SECTION("assignment") {
        parse_test::inspect<Initialized>({"app", "--value", "42"}, [](const auto &actual) {
            CHECK(actual.value == 42);
            CHECK(calls == 1);
        });
    }
    SECTION("input error") {
        parse_test::error<Initialized>({"app", "--unknown"}, clap::parse_errc::unknown_option, 1, "unknown");
        CHECK(calls == 1);
    }
}

TEST_CASE("long value strings own their storage", "[parse][stage04][long]") {
    auto result = [] {
        parse_test::argv_input input{"app", "--output", std::string(300, 'x')};
        return clap::parse<Args>(input.argc(), input.argv());
    }();
    REQUIRE(result);
    REQUIRE(std::holds_alternative<Args>(*result));
    CHECK(std::get<Args>(*result).output == std::string(300, 'x'));
}

TEST_CASE("diagnostic context borrows live input across error copies and moves", "[parse][stage04][long]") {
    const std::string token = "--unrecognized-name";
    auto failure = [&] {
        const char *argv[]{"app", token.c_str()};
        return clap::parse<Args>(2, argv);
    }();
    REQUIRE_FALSE(failure);
    CHECK(failure.error().code == clap::parse_errc::unknown_option);
    CHECK(failure.error().argument_index == 1);
    CHECK(parse_test::contains_context(failure.error().to_string(), "unrecognized-name"));
    CHECK(failure.error().reason == "Unknown option");
    CHECK(failure.error().context == token);
    CHECK(failure.error().context.data() == token.data());

    auto copied = failure.error();
    CHECK(copied.code == failure.error().code);
    CHECK(copied.argument_index == failure.error().argument_index);
    CHECK(copied.reason.data() == failure.error().reason.data());
    CHECK(copied.context.data() == token.data());
    CHECK(copied.to_string() == failure.error().to_string());

    auto moved = std::move(copied);
    CHECK(moved.code == failure.error().code);
    CHECK(moved.argument_index == failure.error().argument_index);
    CHECK(moved.reason.data() == failure.error().reason.data());
    CHECK(moved.context.data() == token.data());
    CHECK(moved.to_string() == failure.error().to_string());
}

TEST_CASE("long value errors preserve indices", "[parse][stage04][long]") {
    SECTION("missing value") {
        parse_test::error<Args>({"app", "--output"}, clap::parse_errc::missing_value, 1, "output");
    }
    SECTION("required field") {
        parse_test::error<Args>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt, "output");
    }
}
