#ifndef CLAP_SETTINGS_H
#define CLAP_SETTINGS_H

#include <clap/annotations.h>
#include <clap/detail/utils.h>

#include <cstddef>
#include <initializer_list>
#include <meta>

namespace clap {

namespace detail {

// Represent one explicit, action-free short or long spelling for help.
struct builtin_name {
    bool is_short;
    char short_name = '\0';
    static_text long_name{};

    // Reject inferred names where help requires explicit spellings.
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

// Hold a statically stored list of help names in structural settings.
struct builtin_names {
    const builtin_name *data;
    std::size_t size;

    // Promote the name list to static storage before retaining pointers in structural settings.
    consteval builtin_names(std::initializer_list<builtin_name> values)
        : data(std::define_static_array(values).data()), size(values.size()) {}
};

} // namespace detail

/**
 * Configure compile-time parsing policies and built-in help.
 *
 * Pass a constant instance as the `Settings` template argument of @ref clap::parse.
 * Policies apply throughout the command tree.
 * Applicable field annotations override global policies.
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
     * Split ordinary vector input tokens at a single byte.
     *
     * Defaults to `","`. Supply a one-byte string to change the delimiter.
     * Set `clap::no_delim` or `""` to disable splitting.
     * Longer strings are rejected at compile time even if no field uses this setting.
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
     * Reserve the option spellings in @ref clap::settings::help_names in every command.
     * They are recognized only while option parsing is active. An immediate @ref clap::remainder
     * captures them from the start, but the command can still be a target of an ancestor's `help`.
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
     * Where the target's help option is reachable, it returns the same text, including
     * `help [COMMAND...]` in the Commands section where available.
     * Help request precedence is defined by @ref clap::parse.
     * An alias not found among the current target's children returns @ref clap::parse_errc::unknown_command.
     * After reaching a command without children, any extra token returns @ref clap::parse_errc::unexpected_argument.
     * No options or separators are interpreted after `help`;
     * option-looking targets and `help help` are unknown commands.
     *
     * The `help` subcommand is recognized only at the selector's position.
     * The help option can be recognized before preceding positional arguments are supplied.
     */
    bool help = true;

    /**
     * Replace the built-in help request's option names.
     *
     * Defaults to `-h` and `--help`.
     * An explicit list replaces both defaults.
     * This list does not rename the built-in `help` subcommand.
     * Use explicit @ref clap::short_arg and @ref clap::long_arg calls, for example
     * `.help_names = {clap::short_arg('H'), clap::long_arg("usage")}`.
     * Inferred names and constant actions are not permitted.
     * Names must be distinct and follow the corresponding annotation's spelling rules,
     * even when help is disabled. The list is stored statically at compile time.
     * Enabled help requires a nonempty list and reserves its names in every command.
     * Disabled help reserves no names.
     */
    detail::builtin_names help_names{short_arg('h'), long_arg("help")};

    /**
     * Continue ordinary positional vector splitting after the `--` separator.
     *
     * By default the effective delimiter still applies. Set false to keep each
     * subsequent token whole, even with an explicit @ref clap::delimiter.
     * Delimiter text in those tokens no longer forces them or earlier candidates
     * into the vector ahead of a required suffix. Conversion and @ref clap::min_items still apply.
     * A `--` consumed as an option value or by @ref clap::remainder is not a separator.
     */
    bool split_after_separator = true;
};

} // namespace clap

#endif
