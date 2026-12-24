#ifndef CLAP_DETAIL_UTILS_H
#define CLAP_DETAIL_UTILS_H

#include <array>
#include <charconv>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <meta>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace clap::detail {

// Hold text promoted to static storage for reflected annotations and structural NTTPs.
// Public members keep the type structural; input strings are never borrowed.
struct static_text {
    const char *data = nullptr;
    std::size_t size = 0;

    constexpr static_text() = default;

    // Promote text to static storage so reflected annotations and NTTPs never borrow input data.
    consteval static_text(std::string_view value) : data(std::define_static_string(value)), size(value.size()) {}

    constexpr std::string_view view() const { return data ? std::string_view{data, size} : ""; }

    // Allow copy-initialization of std::string while preserving embedded nulls.
    constexpr operator std::string() const { return std::string(view()); }
    constexpr operator std::string_view() const noexcept { return view(); }
};

// Unlike std::span, this view is structural and can be nested in promoted records.
template <typename T>
struct static_range {
    const T *data = nullptr;
    std::size_t count = 0;

    constexpr static_range() = default;
    consteval explicit static_range(const std::vector<T> &values)
        : data(std::define_static_array(values).data()), count(values.size()) {}

    constexpr std::span<const T> view() const { return {data, count}; }
};

// Raise a compile-time schema-validation error associated with the offending declaration.
consteval void reject(std::string_view message, std::meta::info where) { throw std::meta::exception(message, where); }

consteval void reject(std::initializer_list<std::string_view> parts, std::meta::info where) {
    std::string message;
    for (const auto part : parts)
        message += part;
    reject(message, where);
}

constexpr std::string to_decimal(std::size_t value) {
    std::array<char, std::numeric_limits<std::size_t>::digits10 + 1> buffer{};
    const auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value);
    return std::string(buffer.data(), result.ptr);
}

} // namespace clap::detail

#endif
