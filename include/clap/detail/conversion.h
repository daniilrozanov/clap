#ifndef CLAP_DETAIL_CONVERSION_H
#define CLAP_DETAIL_CONVERSION_H

#include <clap/annotations.h>
#include <clap/detail/annotations.h>
#include <clap/detail/argument.h>
#include <clap/detail/utils.h>
#include <clap/scan_error.h>
#include <clap/scanner.h>

#include <charconv>
#include <concepts>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <meta>
#include <ranges>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>

namespace clap::detail {

// Only the built-in scanner promises to accept the reflected enumerator aliases.
template <typename T>
struct enum_scanner {};

// Returning the source uses copy-initialization; a cast could select an explicit constructor.
template <typename T, typename Source>
T constant_value(Source &&source) noexcept(std::is_nothrow_convertible_v<Source, T>) {
    return std::forward<Source>(source);
}

template <typename T, typename Source>
T constant_value(const text_constant<Source> &source) noexcept(std::same_as<T, std::string_view> ||
                                                               (std::same_as<Source, std::string_view> &&
                                                                std::is_nothrow_convertible_v<Source, T>)) {
    if constexpr (std::same_as<T, std::string_view> || std::same_as<Source, std::string_view>)
        return source.text.view();
    else
        return std::string(source.text.view());
}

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

inline bool ascii_equal_folded(std::string_view text, std::string_view expected) {
    if (text.size() != expected.size())
        return false;
    for (const auto i : std::views::indices(text.size()))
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
struct scanner<std::string_view> {
    static std::expected<std::string_view, scan_error> scan(std::string_view text) noexcept { return text; }
};

template <>
struct scanner<std::filesystem::path> {
    static std::expected<std::filesystem::path, scan_error> scan(std::string_view text) {
        return std::expected<std::filesystem::path, scan_error>{std::in_place, text};
    }
};

template <>
struct scanner<char> {
    static std::expected<char, scan_error> scan(std::string_view text) noexcept {
        if (text.empty())
            return std::unexpected(scan_error{scan_error::end_of_input});
        if (text.size() == 1)
            return text.front();
        return std::unexpected(scan_error{scan_error::invalid_scanned_value, "Expected exactly one byte"});
    }
};

template <>
struct scanner<bool> {
    static std::expected<bool, scan_error> scan(std::string_view text) noexcept {
        if (text.empty())
            return std::unexpected(scan_error{scan_error::end_of_input});
        if (text == "1" || detail::ascii_equal_folded(text, "true") || detail::ascii_equal_folded(text, "t"))
            return true;
        if (text == "0" || detail::ascii_equal_folded(text, "false") || detail::ascii_equal_folded(text, "f"))
            return false;
        return std::unexpected(scan_error{scan_error::invalid_scanned_value});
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
            return std::unexpected(scan_error{scan_error::end_of_input});
        if (text.front() == '+') {
            text.remove_prefix(1);
            if (text.empty() || !detail::is_digit(text.front()))
                return std::unexpected(scan_error{scan_error::invalid_scanned_value});
        }
        T value{};
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value, 10);
        if (result.ec == std::errc{} && result.ptr == text.data() + text.size())
            return value;
        if (result.ec == std::errc::result_out_of_range && result.ptr == text.data() + text.size())
            return std::unexpected(scan_error{text.front() == '-' ? scan_error::value_negative_overflow
                                                                  : scan_error::value_positive_overflow});
        return std::unexpected(scan_error{scan_error::invalid_scanned_value});
    }
};

template <typename T>
    requires(std::same_as<T, float> || std::same_as<T, double> || std::same_as<T, long double>)
struct scanner<T> {
    static std::expected<T, scan_error> scan(std::string_view text) noexcept {
        if (text.empty())
            return std::unexpected(scan_error{scan_error::end_of_input});
        if (!detail::decimal_number(text))
            return std::unexpected(scan_error{scan_error::invalid_scanned_value});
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
                scan_error{negative ? scan_error::value_negative_underflow : scan_error::value_positive_underflow});
        return std::unexpected(
            scan_error{negative ? scan_error::value_negative_overflow : scan_error::value_positive_overflow});
    }
};

template <typename T>
    requires std::is_enum_v<T>
struct scanner<T> : detail::enum_scanner<T> {
    // Empty enums expand no comparisons that use the input.
    static std::expected<T, scan_error> scan([[maybe_unused]] std::string_view text) noexcept {
        template for (constexpr auto index : std::views::indices(detail::enum_description<^^T>.count)) {
            constexpr auto enumerator = std::meta::enumerators_of(^^T)[index];
            constexpr auto names = detail::enum_description<^^T>.view()[index].names;
            if (detail::has_alias(names.view(), text))
                return [:enumerator:];
        }
        return std::unexpected(scan_error{scan_error::invalid_scanned_value});
    }
};

} // namespace clap

#endif
