#ifndef CLAP_EXAMPLES_EXAMPLE_MAIN_H
#define CLAP_EXAMPLES_EXAMPLE_MAIN_H

#include <clap/help.h>
#include <clap/parse.h>
#include <clap/scan_error.h>
#include <clap/settings.h>

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <format>
#include <initializer_list>
#include <iostream>
#include <meta>
#include <optional>
#include <ostream>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

namespace example {

inline bool first_arg_is(int argc, const char *const *argv, std::initializer_list<std::string_view> names) {
    return argc > 1 && std::ranges::contains(names, std::string_view{argv[1]});
}

// Use C++ enumerator identifiers, never clap::enum_name aliases. The first
// declaration wins when several enumerators have the same underlying value.
template <typename E, bool Enumerable = std::meta::is_enumerable_type(^^E)>
    requires std::is_enum_v<E>
constexpr std::string_view enum_to_string(E value) {
    if constexpr (Enumerable) {
        template for (constexpr auto enumerator : std::define_static_array(std::meta::enumerators_of(^^E))) {
            if (value == [:enumerator:])
                return std::meta::identifier_of(enumerator);
        }
    }
    return "<unnamed>";
}

consteval bool is_specialization(std::meta::info type, std::meta::info primary) {
    type = std::meta::dealias(type);
    return std::meta::has_template_arguments(type) && std::meta::template_of(type) == primary;
}

template <typename T>
consteval std::string_view type_name() {
    constexpr auto type = std::meta::dealias(^^T);
    if constexpr (std::meta::has_template_arguments(type))
        return std::meta::identifier_of(std::meta::template_of(type));
    if constexpr (std::meta::has_identifier(type))
        return std::meta::identifier_of(type);
    else
        return "(unnamed)";
}

inline void indent(std::ostream &out, std::size_t depth) {
    for (const auto _ : std::views::indices(depth))
        out << "    ";
}

// Only inspect public aggregate fields. Standard wrappers are handled before
// reflection, so their implementation details never appear in the output.
template <typename T>
void print_value(std::ostream &out, T &&value, std::size_t depth = 0) {
    using U = std::remove_cvref_t<T>;
    if constexpr (std::same_as<U, std::string> || std::same_as<U, std::string_view> || std::same_as<U, char>) {
        out << std::format("{:?}", value);
    } else if constexpr (std::is_enum_v<U>) {
        const auto name = enum_to_string(value);
        out << type_name<U>() << "::" << name;
        if (name == "<unnamed>")
            out << '(' << std::format("{}", std::to_underlying(value)) << ')';
    } else if constexpr (std::is_arithmetic_v<U>) {
        out << std::format("{}", value);
    } else if constexpr (std::same_as<U, std::monostate>) {
        out << "monostate";
    } else if constexpr (std::same_as<U, clap::scan_error>) {
        out << "scan_error { .code = ";
        print_value(out, value.code(), depth);
        out << ", .msg = ";
        print_value(out, std::string_view{value.msg()}, depth);
        out << " }";
    } else if constexpr (is_specialization(^^U, ^^std::optional)) {
        if (value)
            print_value(out, *value, depth);
        else
            out << "nullopt";
    } else if constexpr (is_specialization(^^U, ^^std::variant)) {
        std::visit([&](const auto &child) { print_value(out, child, depth); }, value);
    } else if constexpr (std::ranges::input_range<T>) {
        out << '[';
        bool first = true;
        for (const auto &element : value) {
            if (!first)
                out << ", ";
            first = false;
            if constexpr (std::same_as<std::ranges::range_value_t<T>, bool>)
                print_value(out, static_cast<bool>(element), depth);
            else
                print_value(out, element, depth);
        }
        out << ']';
    } else {
        out << type_name<U>() << " {\n";
        const auto field = [&](std::string_view name, auto &&item) {
            indent(out, depth + 1);
            out << '.' << name << " = ";
            print_value(out, item, depth + 1);
            out << '\n';
        };
        if constexpr (is_specialization(^^U, ^^clap::parse_error)) {
            field("code", value.code());
            field("location", value.location());
            field("context", value.context());
            field("starts_attached_value", value.starts_attached_value());
            field("cause", value.cause());
            field("supplied", value.supplied());
        } else {
            static_assert(std::is_aggregate_v<U>, "Example printer requires a supported value type");
            template for (constexpr auto member : std::define_static_array(
                              std::meta::nonstatic_data_members_of(^^U, std::meta::access_context::current()))) {
                field(std::meta::identifier_of(member), value.[:member:]);
            }
            if constexpr (std::same_as<U, clap::input_location>)
                field("fragment", value.fragment());
        }
        indent(out, depth);
        out << '}';
    }
}

} // namespace example

// Print parsed values, a diagnostic, or the generated help to stdout.
template <typename Args, clap::settings Options = clap::settings{}, auto Help = clap::default_help{}>
int example_main(int argc, const char *const *argv) {
    const auto result = clap::parse<Args, Options, Help>(argc, argv);
    if (!result) {
        std::cout << "error = ";
        example::print_value(std::cout, result.error());
        std::cout << "\nmessage = ";
        example::print_value(std::cout, result.error().to_string());
        std::cout << '\n';
        return 2;
    }
    if (const auto *help = std::get_if<clap::help_request>(&*result)) {
        std::cout << help->text;
        return 0;
    }
    example::print_value(std::cout, std::get<Args>(*result));
    std::cout << '\n';
    return 0;
}

#endif
