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
    consteval builtin_name(name_factory<Kind>) : builtin_name(annotation{.kind = Kind, .inferred = true}) {}

    // Convert explicit option annotations into structural built-in names, rejecting actions.
    consteval builtin_name(annotation value) : is_short(value.kind == annotation_kind::short_name) {
        if ((value.kind != annotation_kind::short_name && value.kind != annotation_kind::long_name) || value.inferred ||
            value.constant != std::meta::info{})
            reject("clap: built-in names require explicit names without actions in settings::help_names",
                   ^^builtin_name);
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
     * controls whole-token routing to the vector as described in @ref parse-positionals.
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
     * Enabled by default. Reserves @ref clap::settings::help_names in every command
     * and the `help` subcommand in each command with children. Set false to
     * disable both forms and release their names.
     *
     * The option returns a @ref clap::help_request for the active command.
     * At a subcommand selector, `help [COMMAND...]` requests help for that command
     * or a descendant. See @ref parse-help for precedence and path handling.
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
