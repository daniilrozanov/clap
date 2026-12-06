#ifndef CLAP_DETAIL_CONVERSION_H
#define CLAP_DETAIL_CONVERSION_H

#include <clap/detail/argument.h>
#include <clap/detail/schema.h>
#include <clap/scan_error.h>
#include <clap/scanner.h>

#include <charconv>
#include <concepts>
#include <cstddef>
#include <expected>
#include <meta>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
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

inline bool negative_number(std::string_view text) { return text.starts_with('-') && decimal_number(text); }

inline bool ascii_equal_folded(std::string_view text, std::string_view expected) {
    if (text.size() != expected.size())
        return false;
    for (std::size_t i = 0; i < text.size(); ++i)
        if (to_lower(text[i]) != expected[i])
            return false;
    return true;
}

} // namespace clap::detail

namespace clap {

// Conversion sees exactly one complete value; it cannot consume or reroute tokens.
template <>
struct scanner<std::string> {
    static std::expected<std::string, scan_error> scan(std::string_view text) {
        return std::expected<std::string, scan_error>{std::in_place, text};
    }
};

template <>
struct scanner<char> {
    static std::expected<char, scan_error> scan(std::string_view text) noexcept {
        if (text.empty())
            return std::unexpected(scan_error{scan_error::end_of_input, "Unexpected end of input"});
        if (text.size() == 1)
            return text.front();
        return std::unexpected(scan_error{scan_error::invalid_scanned_value, "Expected exactly one byte"});
    }
};

template <>
struct scanner<bool> {
    static std::expected<bool, scan_error> scan(std::string_view text) noexcept {
        if (text.empty())
            return std::unexpected(scan_error{scan_error::end_of_input, "Unexpected end of input"});
        if (text == "1" || detail::ascii_equal_folded(text, "true") || detail::ascii_equal_folded(text, "t"))
            return true;
        if (text == "0" || detail::ascii_equal_folded(text, "false") || detail::ascii_equal_folded(text, "f"))
            return false;
        return std::unexpected(scan_error{scan_error::invalid_scanned_value, "Invalid value"});
    }
};

template <typename T>
    requires(std::same_as<T, signed char> || std::same_as<T, unsigned char> || std::same_as<T, short> ||
             std::same_as<T, unsigned short> || std::same_as<T, int> || std::same_as<T, unsigned> ||
             std::same_as<T, long> || std::same_as<T, unsigned long> || std::same_as<T, long long> ||
             std::same_as<T, unsigned long long>)
struct scanner<T> {
    static std::expected<T, scan_error> scan(std::string_view text) noexcept {
        if (text.empty())
            return std::unexpected(scan_error{scan_error::end_of_input, "Unexpected end of input"});
        if (text.front() == '+') {
            text.remove_prefix(1);
            if (text.empty() || !detail::is_digit(text.front()))
                return std::unexpected(scan_error{scan_error::invalid_scanned_value, "Invalid value"});
        }
        T value{};
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value, 10);
        if (result.ec == std::errc{} && result.ptr == text.data() + text.size())
            return value;
        if (result.ec == std::errc::result_out_of_range && result.ptr == text.data() + text.size())
            return std::unexpected(text.front() == '-'
                                       ? scan_error{scan_error::value_negative_overflow, "Value is below the minimum"}
                                       : scan_error{scan_error::value_positive_overflow, "Value is above the maximum"});
        return std::unexpected(scan_error{scan_error::invalid_scanned_value, "Invalid value"});
    }
};

template <typename T>
    requires(std::same_as<T, float> || std::same_as<T, double> || std::same_as<T, long double>)
struct scanner<T> {
    static std::expected<T, scan_error> scan(std::string_view text) noexcept {
        if (text.empty())
            return std::unexpected(scan_error{scan_error::end_of_input, "Unexpected end of input"});
        if (!detail::decimal_number(text))
            return std::unexpected(scan_error{scan_error::invalid_scanned_value, "Invalid value"});
        // from_chars does not accept a leading plus, unlike the CLI decimal grammar.
        if (text.front() == '+')
            text.remove_prefix(1);
        T value{};
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value, std::chars_format::general);
        if (result.ec == std::errc{})
            return value;

        const bool negative = text.front() == '-';
        if (negative)
            text.remove_prefix(1);
        const auto exponent_position = text.find_first_of("eE");
        const auto significand = text.substr(0, exponent_position);
        const auto point = significand.find('.');
        const auto integer_digits = point == std::string_view::npos ? significand.size() : point;
        const auto first_digit = significand.find_first_not_of("0.");
        std::size_t exponent = 0;
        bool negative_exponent = false;
        if (exponent_position != std::string_view::npos) {
            auto digits = text.substr(exponent_position + 1);
            negative_exponent = digits.front() == '-';
            if (digits.front() == '+' || negative_exponent)
                digits.remove_prefix(1);
            if (std::from_chars(digits.data(), digits.data() + digits.size(), exponent).ec ==
                std::errc::result_out_of_range)
                exponent = text.size();
        }
        // from_chars reports overflow and underflow alike. Their magnitudes are on opposite sides of one.
        const bool underflow = first_digit >= integer_digits
                                   ? negative_exponent || exponent < first_digit - integer_digits
                                   : negative_exponent && exponent > integer_digits - first_digit - 1;
        if (underflow)
            return std::unexpected(
                negative ? scan_error{scan_error::value_negative_underflow, "Value magnitude is too small"}
                         : scan_error{scan_error::value_positive_underflow, "Value magnitude is too small"});
        return std::unexpected(negative
                                   ? scan_error{scan_error::value_negative_overflow, "Value is below the minimum"}
                                   : scan_error{scan_error::value_positive_overflow, "Value is above the maximum"});
    }
};

template <typename T>
    requires std::is_enum_v<T>
struct scanner<T> {
    static std::expected<T, scan_error> scan(std::string_view text) noexcept {
        static constexpr auto entries = detail::enum_entries<T>();
        for (const auto &entry : entries)
            if (text == entry.name.view())
                return entry.value;
        return std::unexpected(scan_error{scan_error::invalid_scanned_value, "Invalid value"});
    }
};

} // namespace clap

#endif
