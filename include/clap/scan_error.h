#ifndef CLAP_SCAN_ERROR_H
#define CLAP_SCAN_ERROR_H

#include <cstdint>

namespace clap {

/**
 * Describe a textual conversion failure without owning its message.
 *
 * Return this error through the expected result of @ref clap::scanner.
 * @ref clap::parse retains it as the cause of an invalid-value error.
 *
 * @par Message lifetime
 * The default message has static lifetime.
 * An explicit message is a borrowed, null-terminated string.
 * Construction and copying do not allocate or copy its text.
 * Its storage must remain valid and unchanged while the error or a diagnostic view uses it.
 * Static storage is sufficient but not required.
 */
class scan_error {
public:
    /** Classify the reason a scanner could not produce a value. */
    enum code : std::uint8_t {
        /// Input ended before a value could be read.
        end_of_input,
        /// Input does not represent a valid value of the target type.
        invalid_scanned_value,
        /// Input does not match an expected literal.
        invalid_literal,
        /// Input does not match expected fill characters.
        invalid_fill,
        /// Input is shorter than the scanner requires.
        length_too_short,
        /// A positive value exceeds the target type's range.
        value_positive_overflow,
        /// A negative value is below the target type's range.
        value_negative_overflow,
        /// A positive nonzero value has a magnitude too small for conversion.
        value_positive_underflow,
        /// A negative nonzero value has a magnitude too small for conversion.
        value_negative_underflow
    };

    /**
     * Store an error code and a borrowed diagnostic message.
     *
     * @param code Failure category.
     * @param message Null-terminated diagnostic text.
     * @pre `message` is non-null and satisfies the message-lifetime requirements of @ref clap::scan_error.
     */
    constexpr scan_error(enum code code, const char *message) noexcept : error_code(code), message(message) {}

    /**
     * Store an error code with its default English diagnostic message.
     *
     * The message has static lifetime.
     * No allocation occurs.
     *
     * @param code Failure category.
     * @pre `code` is one of the declared enumerators.
     */
    constexpr explicit scan_error(enum code code) noexcept : scan_error(code, messages[code]) {}

    /** Return the stored failure category. */
    constexpr auto code() const noexcept -> enum code { return error_code; }

    /** Return the borrowed null-terminated message without transferring ownership. */
    constexpr const char *msg() const noexcept { return message; }

private:
    // TODO: 1. Make default messages configurable and document that interface. 2. Support multiple languages.
    static constexpr const char *messages[]{
        "Unexpected end of input",
        "Invalid value",
        "Invalid literal",
        "Invalid fill",
        "Input is too short",
        "Value is above the maximum",
        "Value is below the minimum",
        "Value magnitude is too small",
        "Value magnitude is too small",
    };

    enum code error_code;

    // Explicit messages remain caller-owned; default messages have static lifetime.
    const char *message;
};

} // namespace clap

#endif
