#ifndef CLAP_TESTS_PARSE_DIAGNOSTICS_SUPPORT_HPP
#define CLAP_TESTS_PARSE_DIAGNOSTICS_SUPPORT_HPP

#include "../support.hpp"

#include <cstddef>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace diagnostic_test {

// Only the parser's error has a meaningful schema site. Never render an expectation.
using expected_error = clap::detail::failure;

inline constexpr clap::scan_error malformed{clap::scan_error::invalid_scanned_value};

void check_error(const auto &actual, const expected_error &expected, const parse_test::argv_input &input) {
    const auto index = expected.location.transform(&clap::input_location::argument_index);
    parse_test::check_failure(actual, input, expected.code, index);
    CHECK(actual.context() == expected.context);
    CHECK(actual.starts_attached_value() == expected.attached);
    if (expected.code == clap::parse_errc::too_few_values)
        CHECK(actual.supplied() == expected.supplied);
    else
        CHECK_FALSE(actual.supplied());

    if (expected.location) {
        const auto &[argument_index, token, offset, length] = *expected.location;
        const auto &location = *actual.location();
        CHECK(location.token == token);
        REQUIRE(location.offset == offset);
        CHECK(location.length == length);
        CHECK(location.fragment() == token.substr(offset, length));
        CHECK(location.fragment().data() == input.storage.at(argument_index).data() + offset);
    }

    REQUIRE(actual.cause().has_value() == expected.cause.has_value());
    if (expected.cause) {
        const auto &cause = *expected.cause;
        CHECK(actual.cause()->code() == cause.code());
        CHECK(std::string_view{actual.cause()->msg()} == cause.msg());
        if (cause.msg() != clap::scan_error{cause.code()}.msg())
            CHECK(actual.cause()->msg() == cause.msg());
    }
}

template <typename Args, clap::settings Settings = clap::settings{}>
std::string diagnostic(std::initializer_list<std::string_view> args, const expected_error &expected,
                       std::initializer_list<std::string_view> content = {}) {
    parse_test::argv_input input(args);
    INFO("argv: " << Catch::StringMaker<std::vector<std::string>>::convert(input.storage));
    const auto result = clap::parse<Args, Settings>(input.argc(), input.argv());
    REQUIRE_FALSE(result);
    check_error(result.error(), expected, input);
    const auto message = result.error().to_string();
    for (const auto part : content) {
        CAPTURE(message, part);
        CHECK(message.contains(part));
    }
    return message;
}

constexpr clap::input_location at(std::size_t index, std::string_view token, std::size_t offset = 0,
                                  std::optional<std::size_t> length = {}) {
    return {
        .argument_index = index, .token = token, .offset = offset, .length = length.value_or(token.size() - offset)};
}

constexpr expected_error expect(clap::parse_errc code, clap::input_location location,
                                clap::input_context context = clap::input_context::ordinary) {
    return {
        .code = code, .context = context, .attached = code == clap::parse_errc::unexpected_value, .location = location};
}

constexpr expected_error expect(clap::parse_errc code, clap::input_context context = clap::input_context::ordinary) {
    return {.code = code, .context = context};
}

constexpr expected_error too_few(std::size_t supplied, clap::input_context context = clap::input_context::ordinary) {
    return {.code = clap::parse_errc::too_few_values, .context = context, .supplied = supplied};
}

constexpr expected_error rejected(clap::input_location location, clap::scan_error cause = malformed,
                                  bool attached = false) {
    return {.code = clap::parse_errc::invalid_value, .attached = attached, .location = location, .cause = cause};
}

constexpr expected_error rejected(clap::input_location location, clap::input_context context) {
    auto expected = rejected(location);
    expected.context = context;
    return expected;
}

constexpr expected_error rejected_attachment(clap::input_location location, clap::scan_error cause = malformed) {
    return rejected(location, cause, true);
}

inline std::string quoted(std::string_view text) { return "'" + std::string(text) + "'"; }

inline void check_choices(std::string_view message, std::initializer_list<std::string_view> choices) {
    CAPTURE(message);
    auto pos = message.find("choices");
    if (choices.size() == 0) {
        CHECK(pos == std::string_view::npos);
        return;
    }
    REQUIRE(pos != std::string_view::npos);
    for (const auto choice : choices) {
        pos = message.find('\'', pos);
        REQUIRE(pos != std::string_view::npos);
        const auto expected = quoted(choice);
        REQUIRE(message.substr(pos).starts_with(expected));
        pos += expected.size();
    }
    CHECK(message.find('\'', pos) == std::string_view::npos);
}

} // namespace diagnostic_test

#endif
