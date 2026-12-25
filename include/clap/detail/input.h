#ifndef CLAP_DETAIL_INPUT_H
#define CLAP_DETAIL_INPUT_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace clap {

/// Routing rules applicable at the original token or at positional completion.
enum class input_context : std::uint8_t {
    ordinary,
    /// A recognized `--` precedes this operand.
    after_separator,
    /// Matching child aliases in a `help` path.
    help_target,
};

/**
 * Locate the failing fragment in the original argv token, in bytes.
 *
 * A separate value uses its own index. An attached value or missing option
 * value uses the option's index. The range selects the scanner input, the
 * unexpected attached value, or the offending spelling (long including `--`
 * up to the first `=`, short just the member). Other operands use the whole
 * token. A zero length identifies supplied empty input.
 * Keep the token bytes alive and unchanged while using the view.
 * @pre offset <= token.size() and length <= token.size() - offset.
 */
struct input_location {
    /// Original zero-based argv index, including the skipped program entry.
    std::size_t argument_index;
    /// Whole token, borrowed from argv.
    std::string_view token;
    /// Zero-based byte offset within token.
    std::size_t offset;
    /// Fragment size in bytes.
    std::size_t length;

    /// The scanner input (possibly empty), offending spelling, short member or operand.
    constexpr std::string_view fragment() const noexcept { return token.substr(offset, length); }
};

namespace detail {

// Views borrow input bytes; indices always refer to the original input.
struct token_ref {
    std::string_view text;
    std::size_t argument_index;

    input_location location(std::string_view part) const noexcept {
        return {.argument_index = argument_index,
                .token = text,
                .offset = static_cast<std::size_t>(part.data() - text.data()),
                .length = part.size()};
    }

    input_location location() const noexcept { return location(text); }
};

// Shared by scopes and value acquisition: consumed values never re-enter token classification.
struct token_cursor {
    int argc;
    const char *const *argv;
    std::size_t position = 1;
    // A buffered operand can be converted after a later separator.
    std::optional<std::size_t> separator{};

    input_context context(std::size_t index) const noexcept {
        return separator && index > *separator ? input_context::after_separator : input_context::ordinary;
    }

    bool empty() const { return argc <= 0 || position >= static_cast<std::size_t>(argc); }
    token_ref take() {
        const auto index = position++;
        return {argv[index], index};
    }
};

} // namespace detail
} // namespace clap

#endif
