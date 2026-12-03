#ifndef CLAP_TESTS_PARSE_SUPPORT_HPP
#define CLAP_TESTS_PARSE_SUPPORT_HPP

#include <catch2/catch_test_macros.hpp>
#include <clap/clap.h>

#include <functional>
#include <initializer_list>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace parse_test {

// Own argument strings and expose a null-terminated argv array.
struct argv_input {
    std::vector<std::string> storage;
    std::vector<char *> pointers;

    // Copy argument strings and build pointers into their storage.
    explicit argv_input(std::initializer_list<std::string_view> values) {
        for (auto value : values)
            storage.emplace_back(value);
        for (auto &value : storage)
            pointers.push_back(value.data());
        pointers.push_back(nullptr);
    }

    // Return the argument count without the null terminator.
    int argc() const { return static_cast<int>(storage.size()); }
    // Return the null-terminated argument pointer array.
    char **argv() { return pointers.data(); }

    // Prevent copying pointers that refer to another input's storage.
    argv_input(const argv_input &) = delete;
    // Prevent assigning pointers that refer to another input's storage.
    argv_input &operator=(const argv_input &) = delete;
};

// Check argv parsing succeeds with Args and pass the result to the supplied check.
template <typename Args, clap::settings Options = clap::settings{}, typename Check>
void inspect(std::initializer_list<std::string_view> values, Check check) {
    argv_input input(values);
    INFO("argv: " << Catch::StringMaker<std::vector<std::string>>::convert(input.storage));
    auto result = clap::parse<Args, Options>(input.argc(), input.argv());
    CHECK(result.has_value());
    if (!result)
        return;
    CHECK(std::holds_alternative<Args>(*result));
    if (std::holds_alternative<Args>(*result))
        check(std::get<Args>(*result));
}

// Check argv parsing produces the expected arguments using the supplied comparison.
template <typename Args, clap::settings Options = clap::settings{}, typename Equal = std::equal_to<>>
void success(const Args &expected, std::initializer_list<std::string_view> values, Equal equal = {}) {
    inspect<Args, Options>(values, [&](const Args &actual) { CHECK(equal(actual, expected)); });
}

// Check a message contains nonempty context without regard to ASCII letter case.
inline bool contains_context(std::string_view message, std::string_view context) {
    // Convert ASCII uppercase letters to lowercase.
    auto lower = [](std::string_view text) {
        std::string result(text);
        for (auto &c : result)
            if (c >= 'A' && c <= 'Z')
                c = static_cast<char>(c - 'A' + 'a');
        return result;
    };
    return !context.empty() && lower(message).find(lower(context)) != std::string::npos;
}

// Check argv parsing fails with the expected error code, argument index, and context.
template <typename Args, clap::settings Options = clap::settings{}>
void error(std::initializer_list<std::string_view> values, clap::parse_errc code, std::optional<std::size_t> index,
           std::string_view context) {
    argv_input input(values);
    INFO("argv: " << Catch::StringMaker<std::vector<std::string>>::convert(input.storage));
    auto result = clap::parse<Args, Options>(input.argc(), input.argv());
    CHECK_FALSE(result.has_value());
    if (result)
        return;
    CHECK(result.error().code == code);
    CHECK(result.error().argument_index == index);
    CHECK(contains_context(result.error().to_string(), context));
}

// Check argv parsing produces a help request and return its text.
template <typename Args, clap::settings Options = clap::settings{}>
std::optional<std::string_view> help(std::initializer_list<std::string_view> values) {
    argv_input input(values);
    INFO("argv: " << Catch::StringMaker<std::vector<std::string>>::convert(input.storage));
    auto result = clap::parse<Args, Options>(input.argc(), input.argv());
    CHECK(result.has_value());
    if (!result)
        return std::nullopt;
    auto request = std::get_if<clap::help_request>(&*result);
    CHECK(request != nullptr);
    if (!request)
        return std::nullopt;
    return request->text;
}

// Check argv parsing produces a version request with the expected text.
template <typename Args, clap::settings Options = clap::settings{}>
void version(std::initializer_list<std::string_view> values, std::string_view expected) {
    argv_input input(values);
    INFO("argv: " << Catch::StringMaker<std::vector<std::string>>::convert(input.storage));
    auto result = clap::parse<Args, Options>(input.argc(), input.argv());
    CHECK(result.has_value());
    if (!result)
        return;
    auto request = std::get_if<clap::version_request>(&*result);
    CHECK(request != nullptr);
    if (request)
        CHECK(request->text == expected);
}

// Check token-span parsing produces the expected arguments.
template <typename Args, clap::settings Options = clap::settings{}>
void span_success(const Args &expected, std::span<const std::string_view> tokens) {
    auto result = clap::parse<Args, Options>(tokens);
    CHECK(result.has_value());
    if (result) {
        CHECK(std::holds_alternative<Args>(*result));
        if (auto actual = std::get_if<Args>(&*result))
            CHECK(*actual == expected);
    }
}

// Check argv and token-span parsing both produce the expected arguments.
template <typename Args, clap::settings Options = clap::settings{}>
void equivalent(const Args &expected, std::initializer_list<std::string_view> command) {
    INFO("command: " << Catch::StringMaker<std::vector<std::string_view>>::convert(command));
    success<Args, Options>(expected, command);
    span_success<Args, Options>(expected, std::span(command.begin() + 1, command.size() - 1));
}

// Check argv and token-span parsing report matching errors with adjusted argument indices.
template <typename Args>
void equivalent_error(std::initializer_list<std::string_view> command, clap::parse_errc code,
                      std::optional<std::size_t> argv_index, std::string_view context) {
    INFO("command: " << Catch::StringMaker<std::vector<std::string_view>>::convert(command));
    error<Args>(command, code, argv_index, context);
    auto result = clap::parse<Args>(std::span(command.begin() + 1, command.size() - 1));
    CHECK_FALSE(result.has_value());
    if (result)
        return;
    CHECK(result.error().code == code);
    CHECK(result.error().argument_index == (argv_index ? std::optional<std::size_t>(*argv_index - 1) : std::nullopt));
    CHECK(contains_context(result.error().to_string(), context));
}

} // namespace parse_test

#endif
