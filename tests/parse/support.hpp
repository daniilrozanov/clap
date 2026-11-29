#ifndef CLAP_TESTS_PARSE_SUPPORT_HPP
#define CLAP_TESTS_PARSE_SUPPORT_HPP

#include <catch2/catch_test_macros.hpp>
#include <clap/clap.h>

#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace parse_test {

struct argv_input {
    std::vector<std::string> storage;
    std::vector<char *> pointers;

    explicit argv_input(std::initializer_list<std::string_view> values) {
        for (auto value : values)
            storage.emplace_back(value);
        for (auto &value : storage)
            pointers.push_back(value.data());
        pointers.push_back(nullptr);
    }

    int argc() const { return static_cast<int>(storage.size()); }
    char **argv() { return pointers.data(); }
};

template <typename Args, clap::settings Options = clap::settings{}>
void success(const Args &expected, std::initializer_list<std::string_view> values) {
    argv_input input(values);
    INFO("argv: " << Catch::StringMaker<std::vector<std::string>>::convert(input.storage));
    auto result = clap::parse<Args, Options>(input.argc(), input.argv());
    CHECK(result.has_value());
    if (!result)
        return;
    CHECK(std::holds_alternative<Args>(*result));
    if (std::holds_alternative<Args>(*result))
        CHECK(std::get<Args>(*result) == expected);
}

template <typename Args, clap::settings Options = clap::settings{}>
void error(std::initializer_list<std::string_view> values, clap::parse_errc code,
           std::optional<std::size_t> index, std::string_view context) {
    argv_input input(values);
    INFO("argv: " << Catch::StringMaker<std::vector<std::string>>::convert(input.storage));
    auto result = clap::parse<Args, Options>(input.argc(), input.argv());
    CHECK_FALSE(result.has_value());
    if (result)
        return;
    CHECK(result.error().code == code);
    CHECK(result.error().argument_index == index);
    CHECK(result.error().message.find(context) != std::string::npos);
}

} // namespace parse_test

#endif
