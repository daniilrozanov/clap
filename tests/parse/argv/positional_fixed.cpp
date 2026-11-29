#include "../support.hpp"
#include <array>
#include <utility>

namespace {
struct Empty {
    bool operator==(const Empty &) const = default;
};
struct One {
    std::string first;
    bool operator==(const One &) const = default;
};
struct Two {
    std::string first;
    std::string second;
    bool operator==(const Two &) const = default;
};
struct Three {
    std::string first;
    std::string second;
    std::string third;
    bool operator==(const Three &) const = default;
};
struct NoAssignment {
    std::string value;
    NoAssignment &operator=(const NoAssignment &) = delete;
};
} // namespace

TEST_CASE("fixed positionals are assigned in order", "[parse][stage02][positional]") {
    SECTION("no fields") { parse_test::success(Empty{}, {"app"}); }
    SECTION("one field") { parse_test::success(One{"first"}, {"app", "first"}); }
    SECTION("two fields") {
        parse_test::success(Two{"first", "second"}, {"app", "first", "second"});
    }
    SECTION("three distinct values") {
        parse_test::success(Three{"a", "b", "c"}, {"app", "a", "b", "c"});
    }
}

TEST_CASE("fixed positional count errors identify the input boundary",
          "[parse][stage02][positional]") {
    SECTION("only required field missing") {
        parse_test::error<One>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt,
                               "first");
    }
    SECTION("last required field missing") {
        parse_test::error<Two>({"app", "a"}, clap::parse_errc::missing_required_argument,
                               std::nullopt, "second");
    }
    SECTION("empty schema") {
        parse_test::error<Empty>({"app", "extra"}, clap::parse_errc::unexpected_argument, 1,
                                 "extra");
    }
    SECTION("filled schema") {
        parse_test::error<One>({"app", "a", "extra"}, clap::parse_errc::unexpected_argument, 2,
                               "extra");
    }
}

TEST_CASE("fixed positionals preserve argument bytes", "[parse][stage02][positional]") {
    const std::array<std::string, 7> values{
        "", "a \tb", "a=b", "-", "Привет", "\"a\\b\"", std::string(300, 'x')};
    for (const auto &value : values) {
        INFO("value: " << value);
        parse_test::success(One{value}, {"app", value});
    }
}

TEST_CASE("positional strings own input", "[parse][stage02][positional]") {
    parse_test::argv_input input{"app", "original"};
    auto result = clap::parse<One>(input.argc(), input.argv());
    REQUIRE(result);
    REQUIRE(std::holds_alternative<One>(*result));
    input.storage[1].assign("changed");
    CHECK(std::get<One>(*result).first == "original");
}

TEST_CASE("positional parsing does not require aggregate assignment",
          "[parse][stage02][positional]") {
    parse_test::argv_input input{"app", "value"};
    auto result = clap::parse<NoAssignment>(input.argc(), input.argv());
    REQUIRE(result);
    REQUIRE(std::holds_alternative<NoAssignment>(*result));
    CHECK(std::get<NoAssignment>(*result).value == "value");
}
