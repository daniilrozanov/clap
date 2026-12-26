#ifndef CLAP_SCANNER_H
#define CLAP_SCANNER_H

namespace clap {

/**
 * Customize conversion of one complete textual value.
 *
 * @tparam T Unwrapped scalar value type.
 *
 * @par Specialization contract
 * - Provide an explicit specialization for a user-defined value type.
 *   No constructor or stream-extraction fallback is provided.
 * - Provide a public static function with this signature:
 *   `std::expected<T, clap::scan_error> scan(std::string_view text)`.
 *   The view parameter is by value. Overloads must leave the call with a temporary view unambiguous.
 *   Declare it `noexcept` when all its operations are nonthrowing.
 * - Interpret the complete supplied value.
 *   Return the converted object on success.
 *   Return an unexpected @ref clap::scan_error for ordinary input failures.
 *   The scanner cannot consume additional tokens or select another field.
 * - Ordinary C++ exceptions may propagate.
 *   See @ref parse-noexcept for how the scanner affects the exception specification of @ref clap::parse.
 * - Input text is borrowed and need not be null-terminated.
 *   A custom result may borrow it if the caller preserves its storage.
 *   Error-message storage must satisfy @ref clap::scan_error.
 *
 * @par Built-in scalar types
 * - `std::string` copies the text unchanged, including empty input.
 * - `std::string_view` borrows the text unchanged, including empty input, without allocation.
 *   The caller must preserve the input bytes while the result is used.
 *   The view is not necessarily null-terminated.
 * - `std::filesystem::path` constructs an owned path from the complete text, including empty input.
 *   Conversion follows `std::filesystem::path(text)`: native narrow-character encoding and `auto_format`.
 *   No existence checks, normalization, or tilde expansion are performed.
 *   Allocation and encoding-conversion exceptions propagate.
 * - `char` accepts exactly one byte.
 *   It does not decode Unicode characters.
 * - `bool` accepts `0`, `1`, `true`, `false`, `t`, and `f`.
 *   Letters are ASCII case-insensitive.
 *   Named Boolean flags use alias actions instead of this conversion.
 * - `signed char`, `unsigned char`, `short`, `int`, `long`, and `long long`,
 *   including their unsigned forms, accept decimal integers within the target range.
 *   Signed integers accept a leading sign.
 *   Unsigned integers accept a leading `+`.
 *   Unsigned integers reject negative input, including `-0`.
 *   Leading zeroes do not select octal notation.
 * - `float`, `double`, and `long double` accept decimal values with an optional sign,
 *   decimal point, and decimal exponent.
 *   Conversion follows `std::from_chars` for the target type.
 *   Successful subnormals and signed zero are retained.
 *   Out-of-range values are errors.
 * - Enums match the exact, case-sensitive text aliases defined by @ref clap::enum_name.
 *   Underlying integer values are not automatic text aliases.
 *
 * @par Built-in conversion rules
 * - The entire value is consumed without whitespace trimming.
 *   Except for platform-dependent path encoding conversion, built-in scanning is independent of the system locale.
 *   Numeric base prefixes, digit separators, hexadecimal notation, `inf`, and `nan` are not accepted.
 * - Empty input to character, Boolean, or numeric scanners produces @ref clap::scan_error::end_of_input.
 *   Enum scanners use their normal alias lookup for empty input.
 * - Malformed values use the default `"Invalid value"` message.
 *   A nonempty character value wider than one byte uses `"Expected exactly one byte"` instead.
 * - Numeric range failures distinguish sign and overflow or underflow through @ref clap::scan_error.
 *   String-view, character, Boolean, numeric, and enum scanning is nonthrowing.
 *   `std::string` and `std::filesystem::path` scanning may allocate.
 * - Type aliases use the scanner of their underlying C++ type.
 *   Wide character types, UTF character types, and pointers have no built-in scanner.
 *
 * @par Parser integration
 * - `std::optional<T>` and `std::vector<T>` use the scanner for `T`.
 *   Their structural requirements are documented in @ref parse-types.
 *   Ordinary vectors apply @ref clap::delimiter and @ref clap::settings::split_after_separator
 *   before scanning each element.
 *   A @ref clap::remainder vector scans each whole token once without splitting.
 * - Constant aliases, counters, and command selection bypass scanning.
 * - A custom enum scanner replaces built-in alias matching. Help and diagnostics do not infer
 *   accepted values from the enumerators or invoke a scanner to discover choices.
 * - Include `<clap/parse.h>` or `<clap/clap.h>` for built-in scanner definitions.
 *   `<clap/scanner.h>` provides only this customization declaration.
 *   `<clap/scan_error.h>` defines the error type.
 */
template <typename T>
struct scanner;

} // namespace clap

#endif
