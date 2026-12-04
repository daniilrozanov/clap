#ifndef CLAP_SCAN_ERROR_H
#define CLAP_SCAN_ERROR_H

#include <cstdint>

namespace clap {

class scan_error {
public:
    enum code : std::uint8_t {
        end_of_input,
        invalid_scanned_value,
        invalid_literal,
        invalid_fill,
        length_too_short,
        value_positive_overflow,
        value_negative_overflow,
        value_positive_underflow,
        value_negative_underflow
    };

    constexpr scan_error(enum code code, const char *message) noexcept : error_code(code), message(message) {}

    constexpr auto code() const noexcept -> enum code { return error_code; }
    constexpr const char *msg() const noexcept { return message; }

private:
    enum code error_code;

    // The caller owns the null-terminated message and keeps it alive while the error is used.
    const char *message;
};

} // namespace clap

#endif
