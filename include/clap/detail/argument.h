#ifndef CLAP_DETAIL_ARGUMENT_H
#define CLAP_DETAIL_ARGUMENT_H

#include <clap/detail/utils.h>
#include <clap/scan_error.h>
#include <clap/scanner.h>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <meta>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
#include <vector>

namespace clap {

template <typename T>
concept text_character =
    std::same_as<std::remove_cvref_t<T>, char> || std::same_as<std::remove_cvref_t<T>, wchar_t> ||
    std::same_as<std::remove_cvref_t<T>, char8_t> || std::same_as<std::remove_cvref_t<T>, char16_t> ||
    std::same_as<std::remove_cvref_t<T>, char32_t>;

template <typename T>
concept countable_type = std::integral<T>;

namespace detail {

constexpr bool is_upper(char c) { return c >= 'A' && c <= 'Z'; }
constexpr bool is_lower(char c) { return c >= 'a' && c <= 'z'; }
constexpr bool is_digit(char c) { return c >= '0' && c <= '9'; }
constexpr bool is_letter(char c) { return is_upper(c) || is_lower(c); }
constexpr char to_lower(char c) { return is_upper(c) ? c - 'A' + 'a' : c; }

// Detect identifier word boundaries at camel-case, acronym and digit/uppercase transitions.
constexpr bool is_boundary(char prev, char curr, char next) {
    return (is_lower(prev) && is_upper(curr)) || (is_digit(prev) && is_upper(curr)) ||
           (is_upper(prev) && is_upper(curr) && is_lower(next));
}

// Convert identifiers to lowercase kebab-case while collapsing and trimming separators.
constexpr std::string to_kebab_case(std::string_view input) {
    std::string result;
    for (const auto i : std::views::indices(input.size())) {
        const char c = input[i];
        const char next = i + 1 < input.size() ? input[i + 1] : '\0';
        if (c == '_' || c == '-') {
            if (!result.empty() && result.back() != '-')
                result.push_back('-');
            continue;
        }
        if (i && is_boundary(input[i - 1], c, next) && !result.empty() && result.back() != '-')
            result.push_back('-');
        result.push_back(to_lower(c));
    }
    if (!result.empty() && result.back() == '-')
        result.pop_back();
    return result;
}

// Check the shared ASCII alphabet and leading-character rule for long and command names.
constexpr bool valid_long_name(std::string_view name) {
    if (name.empty() || !(is_letter(name.front()) || is_digit(name.front())))
        return false;
    for (char c : name)
        if (!is_letter(c) && !is_digit(c) && c != '-' && c != '_' && c != '.')
            return false;
    return true;
}

template <typename T>
inline constexpr bool is_count_type = countable_type<T> && !std::same_as<T, bool> && !text_character<T> &&
                                      !std::same_as<T, signed char> && !std::same_as<T, unsigned char>;

template <typename T>
inline constexpr bool scalar_type = requires {
    static_cast<std::expected<T, scan_error> (*)(std::string_view)>(&scanner<T>::scan);
    { scanner<T>::scan(std::string_view{}) } -> std::same_as<std::expected<T, scan_error>>;
};

enum class receiver_shape : std::uint8_t {
    scalar,
    optional,
    collection,
    variant
};

// Treat an unwrapped receiver as a scalar whose element is the receiver type itself.
template <typename T>
struct receiver_traits {
    using element = T;
    static constexpr receiver_shape shape = receiver_shape::scalar;
};
// Classify an optional receiver and expose its contained value type.
template <typename T>
struct receiver_traits<std::optional<T>> {
    using element = T;
    static constexpr receiver_shape shape = receiver_shape::optional;
};
// Classify a vector receiver as a collection and expose its element type.
template <typename T, typename Allocator>
struct receiver_traits<std::vector<T, Allocator>> {
    using element = T;
    static constexpr receiver_shape shape = receiver_shape::collection;
};
// Identify variant storage for command selectors rather than ordinary value receivers.
template <typename... T>
struct receiver_traits<std::variant<T...>> {
    using element = void;
    static constexpr receiver_shape shape = receiver_shape::variant;
};

// Package receiver shape, reflected element type and counter classification.
struct receiver_info {
    receiver_shape shape;
    std::meta::info element;
    bool countable;
};

template <typename T>
inline constexpr receiver_info receiver = {
    receiver_traits<T>::shape,
    std::meta::dealias(^^typename receiver_traits<T>::element),
    is_count_type<T>,
};

template <typename T>
inline constexpr auto receiver_error = [] consteval -> static_text {
    using element = typename receiver_traits<T>::element;
    if constexpr (receiver_traits<T>::shape == receiver_shape::variant)
        return static_text{"variant requires subcommand"};
    else if constexpr (receiver_traits<element>::shape != receiver_shape::scalar)
        return static_text{"nested wrappers are not supported"};
    else if constexpr (!scalar_type<element>)
        return static_text{"missing or invalid " + std::string(std::meta::display_string_of(^^scanner<element>))};
    else if constexpr (receiver_traits<T>::shape == receiver_shape::collection) {
        if constexpr (!std::is_move_constructible_v<element>)
            return static_text{"vector element must be move constructible"};
    } else if constexpr (!std::is_assignable_v<T &, element &&>)
        return static_text{"cannot assign the scanned value"};
    return {};
}();

} // namespace detail

} // namespace clap

#endif
