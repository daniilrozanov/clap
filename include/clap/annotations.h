#ifndef CLAP_ANNOTATIONS_H
#define CLAP_ANNOTATIONS_H

#include <concepts>
#include <cstddef>
#include <meta>
#include <string_view>
#include <type_traits>

namespace clap {

enum class repeat_policy {
    last_wins,
    error
};

namespace detail {

// Hold text promoted to static storage for reflected annotations and structural NTTPs.
// Public members keep the type structural; input strings are never borrowed.
struct static_text {
    const char *data = nullptr;
    std::size_t size = 0;

    constexpr static_text() = default;

    // Promote text to static storage so reflected annotations and NTTPs never borrow input data.
    consteval static_text(std::string_view value) : data(std::define_static_string(value)), size(value.size()) {}

    constexpr std::string_view view() const { return data ? std::string_view{data, size} : ""; }
};

enum class annotation_kind {
    short_name,
    long_name,
    command_name,
    enum_name,
    count,
    subcommand,
    remainder,
    description,
    value_name,
    on_repeat,
    negative_names,
    size,
};

// Store the common payload of clap annotations for compile-time metadata extraction.
struct annotation {
    annotation_kind kind;
    static_text text{};
    char letter = '\0';
    bool inferred = false;
    // TODO: try to delete std::meta::info member to make annotation non-consteval struct
    std::meta::info constant{};
    repeat_policy repetition = repeat_policy::last_wins;
    bool enabled = false;
};

// Reflect typed action constants, promoting text while preserving full string-literal lengths.
template <typename T>
consteval std::meta::info reflect_action_constant(const T &value) {
    if constexpr (std::is_array_v<T> && std::same_as<std::remove_extent_t<T>, char>)
        return std::meta::reflect_constant(static_text{std::string_view{value, std::extent_v<T> - 1}});
    else if constexpr (std::convertible_to<const T &, std::string_view>)
        return std::meta::reflect_constant(static_text{std::string_view{value}});
    else
        return std::meta::reflect_constant(value);
}

// Create explicit name annotations and act as the marker for inferred names.
template <annotation_kind Kind>
struct name_factory {
    // Create an explicit short-name annotation whose action is inferred from the receiving field.
    consteval annotation operator()(char name) const
        requires(Kind == annotation_kind::short_name)
    {
        return {.kind = Kind, .letter = name};
    }

    // Create an explicit long, command or enumerator name with stable text storage.
    consteval annotation operator()(std::string_view name) const
        requires(Kind != annotation_kind::short_name)
    {
        return {.kind = Kind, .text = static_text{name}};
    }

    // Preserve the full literal spelling, including embedded nulls, for later schema checks.
    template <std::size_t N>
    consteval annotation operator()(const char (&name)[N]) const
        requires(Kind != annotation_kind::short_name)
    {
        return (*this)(std::string_view{name, N - 1});
    }

    // Bind a short alias to a typed constant assignment instead of consuming a value.
    template <typename T>
    consteval annotation operator()(char name, const T &value) const
        requires(Kind == annotation_kind::short_name)
    {
        return {.kind = Kind, .letter = name, .constant = reflect_action_constant(value)};
    }

    // Bind a long alias to a typed constant, preserving both its spelling and constant type.
    template <typename T>
    consteval annotation operator()(std::string_view name, const T &value) const
        requires(Kind == annotation_kind::long_name)
    {
        return {.kind = Kind, .text = static_text{name}, .constant = reflect_action_constant(value)};
    }

    // Preserve the full literal spelling when creating a constant-assigning long alias.
    template <std::size_t N, typename T>
    consteval annotation operator()(const char (&name)[N], const T &value) const
        requires(Kind == annotation_kind::long_name)
    {
        return (*this)(std::string_view{name, N - 1}, value);
    }
};

// Create text-bearing annotations for descriptions and value placeholders.
template <annotation_kind Kind>
struct text_factory {
    // Store description or placeholder text in stable compile-time storage.
    consteval annotation operator()(std::string_view value) const { return {.kind = Kind, .text = static_text{value}}; }
    // Preserve the complete literal, including embedded nulls, in textual annotations.
    template <std::size_t N>
    consteval annotation operator()(const char (&value)[N]) const {
        return (*this)(std::string_view{value, N - 1});
    }
};

// Create annotations that override repetition handling for an individual field.
struct repeat_factory {
    // Record a field-level override of the global repetition policy.
    consteval annotation operator()(repeat_policy value) const {
        return {.kind = annotation_kind::on_repeat, .repetition = value};
    }
};

// Create annotations that enable or disable generated inverse Boolean aliases.
struct negative_factory {
    // Record a field-level override of automatic inverse Boolean name generation.
    consteval annotation operator()(bool enabled) const {
        return {.kind = annotation_kind::negative_names, .enabled = enabled};
    }
};

// Raise a compile-time schema-validation error associated with the offending declaration.
consteval void reject(std::string_view message, std::meta::info where) { throw std::meta::exception(message, where); }

} // namespace detail

inline constexpr detail::name_factory<detail::annotation_kind::short_name> short_arg{};
inline constexpr detail::name_factory<detail::annotation_kind::long_name> long_arg{};
inline constexpr detail::name_factory<detail::annotation_kind::command_name> command_name{};
inline constexpr detail::name_factory<detail::annotation_kind::enum_name> enum_name{};
inline constexpr detail::annotation count{.kind = detail::annotation_kind::count};
inline constexpr detail::annotation subcommand{.kind = detail::annotation_kind::subcommand};
inline constexpr detail::annotation remainder{.kind = detail::annotation_kind::remainder};
inline constexpr detail::text_factory<detail::annotation_kind::description> description{};
inline constexpr detail::text_factory<detail::annotation_kind::value_name> value_name{};
inline constexpr detail::repeat_factory on_repeat{};
inline constexpr detail::negative_factory negative_names{};

} // namespace clap

#endif
