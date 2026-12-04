#include "../examples/example_main.h"

#include <clap/annotations.h>

#include <catch2/catch_test_macros.hpp>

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
    const clap::parse_error error{.code = clap::parse_errc::unknown_option,
                                  .argument_index = 1,
                                  .reason = "Unknown option",
                                  .context = "--unknown"};
    CHECK(printed(error) == "parse_error {\n"
                            "    .code = parse_errc::unknown_option\n"
                            "    .argument_index = 1\n"
                            "    .reason = \"Unknown option\"\n"
                            "    .context = \"--unknown\"\n"
                            "    .cause = nullopt\n"
                            "}");
    CHECK(error.to_string() == "Unknown option: --unknown");
    CHECK(printed(error.to_string()) == "\"Unknown option: --unknown\"");
    const clap::parse_error scanned{
        .code = clap::parse_errc::invalid_value,
        .argument_index = 2,
        .reason = "IP octet is greater than 255",
        .context = "address",
        .cause = clap::scan_error{clap::scan_error::value_positive_overflow, "IP octet is greater than 255"}};
    CHECK(printed(scanned) == "parse_error {\n"
                              "    .code = parse_errc::invalid_value\n"
                              "    .argument_index = 2\n"
                              "    .reason = \"IP octet is greater than 255\"\n"
                              "    .context = \"address\"\n"
                              "    .cause = scan_error { .code = code::value_positive_overflow, "
                              ".msg = \"IP octet is greater than 255\" }\n"
                              "}");
}
