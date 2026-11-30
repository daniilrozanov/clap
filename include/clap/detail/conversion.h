#ifndef CLAP_DETAIL_CONVERSION_H
#define CLAP_DETAIL_CONVERSION_H

#include <clap/argument.h>
#include <clap/detail/schema.h>

#include <charconv>
#include <concepts>
#include <cstddef>
#include <locale>
#include <meta>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <vector>

namespace clap::detail {

template <typename T>
struct enum_entry {
    static_text name;
    T value;
};

// Store typed values, not reflected local declarations, in the retained lookup table.
template <typename T>
consteval auto enum_entries() {
    std::vector<enum_entry<T>> result;
    for (auto enumerator : std::meta::enumerators_of(^^T))
        for (const auto &name : read_named_metadata(enumerator, annotation_kind::enum_name).names)
            result.push_back({static_text{name}, std::meta::extract<T>(enumerator)});
    return std::define_static_array(result);
}

// Decimal grammar only: classification must not depend on receiver type or numeric range.
inline bool decimal_number(std::string_view text) {
    std::size_t i = 0;
    if (i < text.size() && (text[i] == '+' || text[i] == '-'))
        ++i;
    const auto integral_begin = i;
    while (i < text.size() && is_digit(text[i]))
        ++i;
    bool digits = i != integral_begin;
    if (i < text.size() && text[i] == '.') {
        const auto fractional_begin = ++i;
        while (i < text.size() && is_digit(text[i]))
            ++i;
        digits = digits || i != fractional_begin;
    }
    if (!digits)
        return false;
    if (i < text.size() && (text[i] == 'e' || text[i] == 'E')) {
        ++i;
        if (i < text.size() && (text[i] == '+' || text[i] == '-'))
            ++i;
        const auto exponent_begin = i;
        while (i < text.size() && is_digit(text[i]))
            ++i;
        if (i == exponent_begin)
            return false;
    }
    return i == text.size();
}

inline bool negative_number(std::string_view text) {
    return text.starts_with('-') && decimal_number(text);
}

inline bool ascii_equal_folded(std::string_view text, std::string_view expected) {
    if (text.size() != expected.size())
        return false;
    for (std::size_t i = 0; i < text.size(); ++i)
        if (to_lower(text[i]) != expected[i])
            return false;
    return true;
}

template <std::floating_point T>
std::optional<T> convert_floating(std::string_view text) {
    if (!decimal_number(text))
        return std::nullopt;
    // from_chars does not accept a leading plus, unlike the CLI decimal grammar.
    if (text.front() == '+')
        text.remove_prefix(1);
    T value{};
    const auto result =
        std::from_chars(text.data(), text.data() + text.size(), value, std::chars_format::general);
    if (result.ec == std::errc{} && result.ptr == text.data() + text.size())
        return value;
    if (result.ec == std::errc::result_out_of_range) {
        // from_chars reports both overflow and underflow without storing a result.
        // Classic-locale extraction into T preserves its precision and produces zero
        // on underflow. Overflow fails with a nonzero saturated result and is rejected.
        std::istringstream input{std::string(text)};
        input.imbue(std::locale::classic());
        input >> value;
        if (!input.fail() || value == T{})
            return value;
    }
    return std::nullopt;
}

// Conversion sees exactly one complete value; it cannot consume or reroute tokens.
template <typename T>
std::optional<T> convert_value(std::string_view text) {
    if constexpr (std::same_as<T, std::string>) {
        return std::string(text);
    } else if constexpr (std::same_as<T, char>) {
        if (text.size() == 1)
            return text.front();
    } else if constexpr (std::same_as<T, bool>) {
        if (text == "1" || ascii_equal_folded(text, "true") || ascii_equal_folded(text, "t"))
            return true;
        if (text == "0" || ascii_equal_folded(text, "false") || ascii_equal_folded(text, "f"))
            return false;
    } else if constexpr (std::integral<T>) {
        if (text.empty())
            return std::nullopt;
        if (text.front() == '+') {
            text.remove_prefix(1);
            if (text.empty() || !is_digit(text.front()))
                return std::nullopt;
        }
        T value{};
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value, 10);
        if (result.ec == std::errc{} && result.ptr == text.data() + text.size())
            return value;
    } else if constexpr (std::floating_point<T>) {
        return convert_floating<T>(text);
    } else if constexpr (std::is_enum_v<T>) {
        static constexpr auto entries = enum_entries<T>();
        for (const auto &entry : entries)
            if (text == entry.name.view())
                return entry.value;
    }
    return std::nullopt;
}

} // namespace clap::detail

#endif
