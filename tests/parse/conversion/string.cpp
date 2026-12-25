#include "../support.hpp"

#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace custom_text {
struct string {
    std::string value;
};

struct move_only {
    explicit move_only(std::string_view text) : value(text) {}
    move_only(move_only &&) = default;
    move_only &operator=(move_only &&) = default;

    std::string value;
};
} // namespace custom_text

template <>
struct clap::scanner<custom_text::string> {
    static std::expected<custom_text::string, clap::scan_error> scan(std::string_view text) {
        return custom_text::string{std::string{text}};
    }
};

template <>
struct clap::scanner<custom_text::move_only> {
    static std::expected<custom_text::move_only, clap::scan_error> scan(std::string_view text) {
        return custom_text::move_only{text};
    }
};

TEST_CASE("string view scanning preserves bounded and empty input", "[parse][conversion][string_view]") {
    STATIC_REQUIRE(noexcept(clap::scanner<std::string_view>::scan(std::string_view{})));
    const char bytes[]{'a', '\0', 'b', 'c'};
    const std::string_view inputs[]{std::string_view{}, {bytes, 0}, {bytes, 3}};
    for (const auto text : inputs) {
        CAPTURE(text);
        const auto result = clap::scanner<std::string_view>::scan(text);
        REQUIRE(result);
        CHECK(*result == text);
        CHECK(result->data() == text.data());
    }
}

TEST_CASE("positional string views borrow input across result copies and moves", "[parse][conversion][string_view]") {
    struct args {
        std::string_view value;
    };
    const std::string inputs[]{"", "a \tb,c", "Привет", std::string(300, 'x')};
    for (const auto &text : inputs) {
        CAPTURE(text);
        auto result = [&] {
            const char *tokens[]{"app", text.c_str()};
            return clap::parse<args>(2, tokens);
        }();
        const auto &actual = parse_test::require_result<args>(result);
        CHECK(actual.value == text);
        CHECK(actual.value.data() == text.data());
        auto copy = result;
        auto moved = std::move(copy);
        const auto &after_move = parse_test::require_result<args>(moved);
        CHECK(after_move.value == text);
        CHECK(after_move.value.data() == text.data());
    }
    parse_test::error<args>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt, "'VALUE'");
}

TEST_CASE("custom strings use explicit scanners for scalar optional and vector fields",
          "[parse][conversion][scanner]") {
    struct args {
        custom_text::string value;
        [[= clap::long_arg]] std::optional<custom_text::string> maybe;
        [[= clap::long_arg]] std::vector<custom_text::string> values;
    };
    const auto actual =
        parse_test::after_input_destruction<args>({"app", "a,b", "--maybe=", "--values", "first,,last"});
    CHECK(actual.value.value == "a,b");
    REQUIRE(actual.maybe);
    CHECK(actual.maybe->value.empty());
    REQUIRE(actual.values.size() == 3);
    CHECK(actual.values[0].value == "first");
    CHECK(actual.values[1].value.empty());
    CHECK(actual.values[2].value == "last");
}

TEST_CASE("move-only scanner results replace optional values and populate vectors", "[parse][conversion][scanner]") {
    struct args {
        [[= clap::long_arg]] std::optional<custom_text::move_only> label;
        std::vector<custom_text::move_only> values;
    };
    parse_test::inspect<args>({"app", "--label=old", "first,second", "--label=new"}, [](const auto &actual) {
        REQUIRE(actual.label);
        CHECK(actual.label->value == "new");
        REQUIRE(actual.values.size() == 2);
        CHECK(actual.values[0].value == "first");
        CHECK(actual.values[1].value == "second");
    });
}
