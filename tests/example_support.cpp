#include "../examples/example_main.h"

#include <clap/annotations.h>

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace {

enum class Sparse : int {
    Negative = -20,
    Zero = 0,
    Far[[= clap::enum_name("cli-alias")]] = 1000,
    Same = 1000
};

enum Unscoped {
    Small = 2,
    Large = 5000
};

enum class Opaque : unsigned;

struct Empty {};

struct Child {
    bool enabled;
    std::vector<std::string> values;
};

struct Arguments {
    Sparse mode;
    std::optional<int> absent;
    std::optional<int> present;
    std::variant<std::monostate, Child> command;
};

template <typename T>
std::string printed(const T &value) {
    std::ostringstream out;
    example::print_value(out, value);
    return out.str();
}

} // namespace

TEST_CASE("example enum names use reflection rather than CLI aliases", "[examples]") {
    STATIC_REQUIRE(example::enum_to_string(Sparse::Negative) == "Negative");
    STATIC_REQUIRE(example::enum_to_string(Sparse::Far) == "Far");
    STATIC_REQUIRE(example::enum_to_string(Sparse::Same) == "Far");
    STATIC_REQUIRE(example::enum_to_string(Small) == "Small");
    STATIC_REQUIRE(example::enum_to_string(Large) == "Large");
    STATIC_REQUIRE(example::enum_to_string(static_cast<Sparse>(42)) == "<unnamed>");
    STATIC_REQUIRE(example::enum_to_string(static_cast<Opaque>(0)) == "<unnamed>");

    CHECK(printed(Sparse::Far) == "Sparse::Far");
    CHECK(printed(static_cast<Sparse>(-1)) == "Sparse::<unnamed>(-1)");
}

TEST_CASE("example printer visits aggregate fields and selected command values", "[examples]") {
    const Arguments args{Sparse::Far, std::nullopt, 0, Child{true, {"--alias", "a=b", ""}}};
    CHECK(printed(args) == "Arguments {\n"
                           "    .mode = Sparse::Far\n"
                           "    .absent = nullopt\n"
                           "    .present = 0\n"
                           "    .command = Child {\n"
                           "        .enabled = true\n"
                           "        .values = [\"--alias\", \"a=b\", \"\"]\n"
                           "    }\n"
                           "}");
    CHECK(printed(Empty{}) == "Empty {\n}");
    CHECK(printed(std::variant<std::monostate, Child>{}) == "monostate");
    CHECK(printed(std::vector<bool>{true, false}) == "[true, false]");
}

TEST_CASE("example printer escapes text and retains numeric character values", "[examples]") {
    CHECK(printed(std::string{"a\n\"\\\0b", 6}) == "\"a\\n\\\"\\\\\\u{0}b\"");
    CHECK(printed('\t') == "'\\t'");
    CHECK(printed(static_cast<signed char>(-12)) == "-12");
    CHECK(printed(static_cast<unsigned char>(200)) == "200");
    CHECK(printed(false) == "false");
    CHECK(printed(std::string_view{"hello"}) == "\"hello\"");
}

TEST_CASE("example diagnostics expose structured fields and rendered text", "[examples]") {
    const auto field = [](std::string_view output, std::string_view name) {
        const auto start = output.find(name);
        if (start == std::string_view::npos)
            return std::string_view{};
        output.remove_prefix(start + name.size());
        return output.substr(0, output.find('\n'));
    };

    const char *tokens[]{"app", "--unknown"};
    const auto result = clap::parse<Empty>(2, tokens);
    REQUIRE_FALSE(result);
    const auto unknown = printed(result.error());
    CHECK(field(unknown, "code").contains("unknown_option"));
    CHECK(field(unknown, "token").contains("--unknown"));
    CHECK(field(unknown, "cause").contains("nullopt"));
    const auto message = printed(result.error().to_string());
    CHECK(message.contains("unknown option"));
    CHECK(message.contains("--unknown"));

    struct options {
        [[= clap::long_arg]] std::uint8_t address = 0;
        [[= clap::min_items(2)]] std::vector<int> items;
    };
    const char *input[]{"app", "1", "--address=300"};
    const auto scanned = clap::parse<options>(3, input);
    REQUIRE_FALSE(scanned);
    const auto output = printed(scanned.error());
    CHECK(field(output, "code").contains("invalid_value"));
    CHECK(field(output, "argument_index").contains("2"));
    CHECK(field(output, "token").contains("--address=300"));
    CHECK(field(output, "offset").contains("10"));
    CHECK(field(output, "length").contains("3"));
    CHECK(field(output, "fragment").contains(printed(std::string_view{"300"})));
    CHECK(field(output, "context").contains("ordinary"));
    CHECK(field(output, "starts_attached_value").contains("true"));
    CHECK(field(output, "cause").contains("value_positive_overflow"));
    CHECK(field(output, "cause").contains("Value is above the maximum"));

    const auto missing = clap::parse<options>(1, tokens);
    REQUIRE_FALSE(missing);
    const auto counts = printed(missing.error());
    CHECK(field(counts, "supplied").contains("0"));
}
