#ifndef CLAP_TESTS_PARSE_SUPPORT_HPP
#define CLAP_TESTS_PARSE_SUPPORT_HPP

#include <catch2/catch_test_macros.hpp>
#include <clap/clap.h>

#include <cstddef>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace parse_test {

struct argv_input {
    std::vector<std::string> storage;
    std::vector<char *> pointers;

    explicit argv_input(std::initializer_list<std::string_view> values) : storage(values.begin(), values.end()) {
        pointers.reserve(storage.size() + 1);
        for (auto &value : storage)
            pointers.push_back(value.data());
        pointers.push_back(nullptr);
    }

    int argc() const { return static_cast<int>(storage.size()); }
    char **argv() { return pointers.data(); }

    // Prevent copying pointers that refer to another input's storage.
    argv_input(const argv_input &) = delete;
    argv_input &operator=(const argv_input &) = delete;
};

template <typename T>
T one() {
    if constexpr (std::is_same_v<T, char>)
        return '1';
    else if constexpr (std::is_arithmetic_v<T>)
        return T{1};
    else
        return T{"1"};
}

template <typename T>
auto &require_result(auto &result) {
    if (!result)
        FAIL("parse failed: " << result.error().to_string());
    REQUIRE(std::holds_alternative<T>(*result));
    return std::get<T>(*result);
}

// Check errors while their tokens are live. Only use this for results independent of argv.
template <typename Args>
Args after_input_destruction(std::initializer_list<std::string_view> values) {
    argv_input input(values);
    CAPTURE(input.storage);
    auto result = clap::parse<Args>(input.argc(), input.argv());
    return std::move(require_result<Args>(result));
}

// Inspect borrowing receivers while their input is still alive.
template <typename Args, clap::settings Options = clap::settings{}, typename Check>
void inspect(std::initializer_list<std::string_view> values, Check check) {
    argv_input input(values);
    CAPTURE(input.storage);
    const auto result = clap::parse<Args, Options>(input.argc(), input.argv());
    check(require_result<Args>(result));
}

template <typename Args, clap::settings Options = clap::settings{}>
void success(const Args &expected, std::initializer_list<std::string_view> values) {
    inspect<Args, Options>(values, [&](const Args &actual) { CHECK(actual == expected); });
}

template <typename Args, typename Exception>
void throws(std::initializer_list<std::string_view> values) {
    argv_input input(values);
    CAPTURE(input.storage);
    REQUIRE_THROWS_AS(clap::parse<Args>(input.argc(), input.argv()), Exception);
}

template <typename Args, clap::settings Options = clap::settings{}, auto Help = clap::default_help{}>
std::string_view help(std::initializer_list<std::string_view> values) {
    argv_input input(values);
    CAPTURE(input.storage);
    const auto result = clap::parse<Args, Options, Help>(input.argc(), input.argv());
    return require_result<clap::help_request>(result).text;
}

void check_failure(const auto &failure, const argv_input &input, clap::parse_errc code,
                   std::optional<std::size_t> index) {
    CHECK(failure.code() == code);
    const auto &location = failure.location();
    REQUIRE(location.has_value() == index.has_value());
    if (index) {
        CHECK(location->argument_index == *index);
        const auto &token = input.storage.at(*index);
        CHECK(location->token == token);
        CHECK(location->token.data() == token.data());
    }
}

template <typename Args, clap::settings Options = clap::settings{}>
void error(std::initializer_list<std::string_view> values, clap::parse_errc code, std::optional<std::size_t> index,
           std::string_view context) {
    argv_input input(values);
    CAPTURE(input.storage);
    const auto result = clap::parse<Args, Options>(input.argc(), input.argv());
    REQUIRE_FALSE(result);
    check_failure(result.error(), input, code, index);
    const auto message = result.error().to_string();
    CAPTURE(message, context);
    REQUIRE_FALSE(context.empty());
    CHECK(message.contains(context));
}

} // namespace parse_test

#endif
