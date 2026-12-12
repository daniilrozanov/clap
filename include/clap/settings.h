#ifndef CLAP_SETTINGS_H
#define CLAP_SETTINGS_H

#include <clap/annotations.h>
#include <clap/detail/utils.h>

#include <cstddef>
#include <initializer_list>
#include <meta>
#include <string_view>

namespace clap {

namespace detail {

// Represent one explicit, action-free short or long spelling for a built-in request.
struct builtin_name {
    bool is_short;
    char short_name = '\0';
    static_text long_name{};

    // Reject inferred names where built-in requests require explicit spellings.
    template <annotation_kind Kind>
    consteval builtin_name(name_factory<Kind>) : is_short(Kind == annotation_kind::short_name) {
        reject("clap: built-in names require explicit names without actions", ^^builtin_name);
    }

    // Convert explicit option annotations into structural built-in names, rejecting actions.
    consteval builtin_name(annotation value) : is_short(value.kind == annotation_kind::short_name) {
        if ((value.kind != annotation_kind::short_name && value.kind != annotation_kind::long_name) || value.inferred ||
            value.constant != std::meta::info{})
            reject("clap: built-in names require explicit names without actions", ^^builtin_name);
        short_name = value.letter;
        long_name = value.text;
    }
};

// Hold a statically stored list of built-in request names in structural settings.
struct builtin_names {
    const builtin_name *data;
    std::size_t size;

    // Promote the name list to static storage before retaining pointers in structural settings.
    consteval builtin_names(std::initializer_list<builtin_name> values)
        : data(std::define_static_array(values).data()), size(values.size()) {}
};

// Distinguish disabled version reporting from configured text, including an empty string.
struct version_text {
    bool configured = false;
    static_text value{};

    constexpr version_text() = default;

    // Enable version reporting and preserve its configured text in static storage.
    consteval version_text(std::string_view text) : configured(true), value(text) {}

    // Preserve the full literal length when configuring version text.
    template <std::size_t N>
    consteval version_text(const char (&text)[N]) : version_text(std::string_view{text, N - 1}) {}
};

} // namespace detail

/**
 * Configure compile-time parsing policies and built-in requests.
 *
 * Pass a constant instance as the `Settings` template argument of @ref clap::parse.
 * Policies apply throughout the command tree.
 * Applicable field annotations override global policies.
 *
 * @par Built-in names
 * - Initialize name lists with explicit @ref clap::short_arg and @ref clap::long_arg calls.
 *   For example, `.help_names = {clap::short_arg('H'), clap::long_arg("usage")}`.
 * - Inferred names and constant actions are not permitted.
 *   Names follow the corresponding annotation's spelling rules.
 *   Names within each list must be distinct even when the request is disabled.
 * - An enabled request requires a nonempty name list.
 *   Its names must not collide with other active option names in its command.
 *   Disabled requests do not reserve names.
 * - Text and name lists are stored in static storage at compile time.
 */
struct settings {
    /**
     * Set the default repetition policy for ordinary named single values and flags.
     *
     * By default, the last occurrence wins.
     * Set `clap::repeat_policy::error` to reject a second occurrence through any alias.
     * @ref clap::on_repeat overrides this policy for one field.
     * Collections and @ref clap::count counters retain their accumulation behavior.
     */
    repeat_policy on_repeat = repeat_policy::last_wins;

    /**
     * Split ordinary vector input tokens at this exact string.
     *
     * Defaults to `","`; multi-character delimiters are supported.
     * Set `clap::no_delim` or `""` to disable splitting.
     * Applies to named and positional vectors throughout the command tree.
     * @ref clap::delimiter overrides this setting for one field and defines
     * splitting, empty-element, and accumulation behavior.
     * Scalars and raw @ref clap::remainder capture are not split.
     * For positional vectors followed by required singles, the effective delimiter also
     * controls whole-token routing to the vector as documented by @ref clap::parse.
     */
    detail::delimiter_text delimiter = ",";

    /**
     * Enable generated inverse long aliases for Boolean flags.
     *
     * Disabled by default.
     * When enabled, generate inverse aliases as described by @ref clap::negative_names.
     * @ref clap::negative_names overrides this policy for one field.
     */
    bool negative_names = false;

    /**
     * Enable the built-in help request in every command.
     *
     * Enabled by default.
     * Recognize the option spellings in @ref clap::settings::help_names in every command.
     * Each command with child commands also gets a built-in `help` subcommand.
     * This rule applies recursively; leaf commands do not get a `help` subcommand.
     * Its name is always `help`, independent of @ref clap::settings::help_names,
     * and cannot collide with a user command name or alias in the same selector.
     * Set false to disable both forms and release their names.
     * Recognition returns a @ref clap::help_request.
     * The option form and `help` without arguments return the active command's help.
     * `help [COMMAND...]` accepts a path of child command aliases, starting at the active command.
     * Each alias is matched exactly and case-sensitively in the preceding command's selector.
     * It returns the final command's help using its canonical path, at any nesting depth,
     * without selecting or constructing commands along the path or parsing their arguments.
     * Required fields along the target path, including positional prefixes, need no values.
     * Normal root initialization still occurs as described by @ref clap::parse.
     * The text is identical to that command's help option, including
     * `help [COMMAND...]` in the Commands section where available.
     * Terminal-request precedence is defined by @ref clap::parse.
     * An alias not found among the current target's children returns @ref clap::parse_errc::unknown_command.
     * After reaching a command without children, any extra token returns @ref clap::parse_errc::unexpected_argument.
     * No options or separators are interpreted after `help`;
     * option-looking targets and `help help` are unknown commands.
     *
     * The `help` subcommand is recognized only at the selector's position.
     * For `app PROJECT COMMAND`, `app help` supplies `"help"` as `PROJECT`,
     * whereas `app my-project help` requests help. The help option can be
     * recognized before preceding positional arguments are supplied.
     */
    bool help = true;

    /**
     * Replace the built-in help request's option names.
     *
     * Defaults to `-h` and `--help`.
     * An explicit list replaces both defaults.
     * This list does not rename the built-in `help` subcommand.
     * The built-in name requirements of @ref clap::settings apply.
     */
    detail::builtin_names help_names{short_arg('h'), long_arg("help")};

    /**
     * Supply the application's version text and enable the root version request.
     *
     * Disabled by default.
     * Assigning text enables the request, including when the text is empty.
     * For example, `.version = "app 1.2.3"`.
     * Recognition returns the supplied text unchanged in a @ref clap::version_request.
     * Child commands do not inherit this request.
     * Terminal-request precedence is defined by @ref clap::parse.
     */
    detail::version_text version{};

    /**
     * Replace the root version request's option names.
     *
     * Defaults to `--version` with no short alias.
     * An explicit list replaces this default.
     * Setting names alone does not enable the request.
     * The built-in name requirements of @ref clap::settings apply.
     */
    detail::builtin_names version_names{long_arg("version")};
};

} // namespace clap

#endif
