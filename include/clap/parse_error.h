#ifndef CLAP_PARSE_ERROR_H
#define CLAP_PARSE_ERROR_H

#include <clap/detail/input.h>
#include <clap/detail/nothrow.h>
#include <clap/detail/schema.h>
#include <clap/scan_error.h>
#include <clap/settings.h>

#include <cstddef>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace clap {

/** Classify the first command-line input error reported by @ref clap::parse. */
enum class parse_errc : int {
    /// A long option, short option, or short-group member is not recognized.
    unknown_option,
    /// A value-taking option has neither an attached value nor a following token.
    missing_value,
    /// A zero-value option, including help, received an attached long-option value.
    unexpected_value,
    /// Textual conversion failed or a counter overflowed.
    invalid_value,
    /// A named single value or flag occurred again under the rejecting repetition policy.
    repeated_argument,
    /// A token has no positional receiver.
    unexpected_argument,
    /// A token at the command selector does not match a command alias.
    unknown_command,
    /// Normal completion found a missing required field.
    missing_required_argument,
    /// Normal completion found a required selector with no command selected.
    missing_command,
    /// A token reached a command selector after `--`.
    command_recognition_disabled,
    /// Normal completion found an unmet positional vector minimum.
    too_few_values,
};

namespace detail {

template <typename Args, settings Options, auto Help>
auto parse_input(token_cursor cursor) noexcept(nothrow_parse_input<Args, Options>());

// Each subtree numbers its command first, then its fields, bindings (including help),
// and child subtrees in declaration order. Only rendering walks the tree at runtime.
constexpr std::size_t field_site(std::size_t index) noexcept { return 1 + index; }

constexpr std::size_t local_sites(const schema &node) noexcept {
    return field_site(node.fields().size()) + node.binding_table.count;
}

consteval std::size_t site_count(const schema &node, std::optional<std::size_t> before = {}) {
    auto count = local_sites(node);
    for (const auto &command : node.commands()) {
        if (command.alternative == before)
            break;
        count += site_count(*command.child);
    }
    return count;
}

consteval std::size_t binding_site(const schema &node, const binding_record &binding) {
    return field_site(node.fields().size()) + (&binding - node.binding_table.data);
}

struct diagnostic_site {
    const schema *scope;
    const field_record *field = nullptr;
    const binding_record *binding = nullptr;
};

inline diagnostic_site resolve_site(const schema &node, std::size_t &index) noexcept {
    if (index >= local_sites(node)) {
        index -= local_sites(node);
        for (const auto &command : node.commands())
            if (const auto site = resolve_site(*command.child, index); site.scope)
                return site;
        return {nullptr};
    }
    if (!index)
        return {&node};
    --index;
    if (index < node.fields().size())
        return {&node, &node.fields()[index]};
    index -= node.fields().size();
    return {&node, binding_owner(node.fields(), index), &node.binding_table.view()[index]};
}

struct failure {
    parse_errc code;
    input_context context = input_context::ordinary;
    bool attached = false;
    std::size_t site = 0;
    std::optional<input_location> location{};
    std::optional<scan_error> cause{};
    std::size_t supplied = 0;

    std::string format(const schema &root) const;
};

} // namespace detail

/**
 * A trivially copyable description of the first command-line error.
 *
 * Construction, copying and inspection neither allocate nor throw.
 * `std::format("{}", error)` produces the same diagnostic as `error.to_string()`
 * and accepts the standard string format specifiers.
 *
 * Keep the input token bytes alive and unchanged while using the location or
 * formatting the error. The argv pointer array need not survive. Independently
 * preserve custom scanner message storage as required by @ref clap::scan_error.
 * Copying the error does not extend either lifetime.
 */
template <typename Args, settings Settings = settings{}>
class parse_error {
public:
    constexpr parse_errc code() const noexcept { return facts.code; }

    /// No location for requirements checked at normal completion.
    constexpr const std::optional<input_location> &location() const noexcept { return facts.location; }

    /// Routing at the original input position, even for delayed conversions.
    constexpr input_context context() const noexcept { return facts.context; }

    /// True if the rejected fragment begins the option's attached value,
    /// including an empty value but excluding subsequent split elements.
    constexpr bool starts_attached_value() const noexcept {
        return facts.code == parse_errc::unexpected_value || facts.attached;
    }

    /// Original scanner error; empty for counter overflow and other non-scan errors.
    constexpr const std::optional<scan_error> &cause() const noexcept { return facts.cause; }

    /// Number of supplied elements for too_few_values, excluding initializer elements.
    constexpr std::optional<std::size_t> supplied() const noexcept {
        return facts.code == parse_errc::too_few_values ? std::optional{facts.supplied} : std::nullopt;
    }

    /// Render an owned diagnostic using CLI spellings, positional labels and quoted
    /// input, prefixed with the canonical path only in a command tree. ASCII controls
    /// are escaped; the argv index is omitted. Allocation failures propagate to the caller.
    /// See @ref parse-completion for how input context affects the choices shown.
    std::string to_string() const { return facts.format(detail::command_schema<Args, Settings>); }

private:
    template <typename T, settings Options, auto Help>
    friend auto detail::parse_input(detail::token_cursor) noexcept(detail::nothrow_parse_input<T, Options>());

    explicit constexpr parse_error(const detail::failure &error) noexcept : facts(error) {}

private:
    detail::failure facts;
};

namespace detail {

struct escape_options {
    bool quote = true;
};

inline std::string escaped(std::string_view input, escape_options options = {}) {
    constexpr std::string_view escapes = "\a\b\f\n\r\t\v";
    constexpr std::string_view escape_codes = "abfnrtv";
    constexpr std::string_view hex = "0123456789abcdef";
    constexpr auto is_ascii_control = [](unsigned char byte) {
        constexpr unsigned char ascii_delete = 0x7f;
        return byte < ' ' || byte >= ascii_delete;
    };

    std::string output;
    if (options.quote)
        output += '\'';
    for (const unsigned char c : input) {
        if (const auto pos = escapes.find(c); pos != std::string_view::npos) {
            output += '\\';
            output += escape_codes[pos];
        } else if (is_ascii_control(c)) {
            output += "\\x";
            output += hex[c / 16];
            output += hex[c % 16];
        } else {
            if (options.quote && (c == '\'' || c == '\\'))
                output += '\\';
            output += c;
        }
    }
    if (options.quote)
        output += '\'';
    return output;
}

struct diagnostic_formatter {
    const failure &error;
    diagnostic_site site;

    std::string command_path() const { return escaped(site.scope->path.view(), {.quote = false}); }

    std::string message() const {
        switch (error.code) {
        case parse_errc::unknown_option:
            return std::format("unknown option {}", unknown_spelling());
        case parse_errc::missing_value:
            return with_choices(std::format("missing value for {}", subject()));
        case parse_errc::unexpected_value:
            return std::format("unexpected value {} for {}", fragment(), subject());
        case parse_errc::invalid_value:
            return error.cause ? with_choices(scan_failure()) : std::format("counter overflow for {}", subject());
        case parse_errc::repeated_argument:
            return std::format("repeated argument {}", subject());
        case parse_errc::unexpected_argument:
            return std::format("unexpected argument {}", fragment());
        case parse_errc::unknown_command:
            return with_choices(std::format("unknown command {} for {}", fragment(), subject()));
        case parse_errc::missing_required_argument:
            return with_choices(missing_required_argument());
        case parse_errc::missing_command:
            return with_choices(std::format("missing command {}", subject()));
        case parse_errc::command_recognition_disabled:
            return std::format("cannot select {} for {} after '--'; commands are recognized only before '--'",
                               fragment(), subject());
        case parse_errc::too_few_values:
            return with_choices(too_few_values());
        }
        std::unreachable();
    }

private:
    std::string fragment() const { return escaped(error.location->fragment()); }

    std::string in_group(std::string_view spelling) const {
        return std::format("{} in {}", spelling, escaped(error.location->token));
    }

    std::string unknown_spelling() const {
        const auto &location = *error.location;
        if (!location.offset)
            return fragment();
        if (location.token.size() == 2)
            return escaped(location.token);
        return in_group(escaped(std::format("-{}", location.fragment())));
    }

    bool grouped_short_option() const {
        if (!site.binding->is_short)
            return false;
        const auto &location = *error.location;
        if (error.cause)
            return error.attached && location.offset > 2;
        return location.offset > 1 || (!site.binding->takes_value() && location.token.size() > 2);
    }

    std::string subject() const {
        if (!site.binding)
            return escaped(site.field->value_name.view());
        auto spelling = escaped(option_spelling(*site.binding));
        if (grouped_short_option())
            return in_group(spelling);
        return spelling;
    }

    std::string missing_required_argument() const {
        const auto aliases = site.scope->bindings(*site.field);
        if (aliases.empty())
            return std::format("missing required argument {}", subject());

        std::string alternatives;
        for (const auto &alias : aliases) {
            if (!alternatives.empty())
                alternatives += " or ";
            alternatives += escaped(option_spelling(alias));
        }
        return std::format("missing required option {}", alternatives);
    }

    std::string scan_failure() const {
        const bool literal_equal =
            error.attached && site.binding->is_short && error.location->fragment().starts_with('=');
        const auto hint = literal_equal ? ": '=' is part of an attached short-option value" : "";
        constexpr std::string_view generic = scan_error{scan_error::invalid_scanned_value}.msg();
        const std::string_view reason = error.cause->msg();
        if (reason.empty() || reason == generic)
            return std::format("invalid value {} for {}{}", fragment(), subject(), hint);

        const auto value = reason.starts_with(generic) ? fragment() : std::format("invalid value {}", fragment());
        return std::format("{} for {}: {}{}", value, subject(), escaped(reason, {.quote = false}), hint);
    }

    std::string too_few_values() const {
        const auto minimum = site.field->min_items;
        return std::format("expected at least {} {} for {}, got {}", minimum, minimum == 1 ? "value" : "values",
                           subject(), error.supplied);
    }

    fragment_position position() const {
        if (error.location && error.location->offset)
            return fragment_position::interior;
        if (error.location && error.location->length < error.location->token.size())
            return fragment_position::prefix;
        return fragment_position::whole_token;
    }

    bool available(std::string_view name, fragment_position where) const {
        const auto availability = site.field->availability(name, where);
        return availability == choice_availability::always || (availability == choice_availability::after_separator &&
                                                               error.context == input_context::after_separator);
    }

    std::string with_choices(std::string text) const {
        std::string_view separator = "; choices: ";
        const auto append = [&](std::string_view name) {
            text += separator;
            text += escaped(name);
            separator = ", ";
        };
        if (site.field->kind == field_kind::selector) {
            for (const auto &command : site.scope->commands())
                for (const auto &name : command.child->names())
                    append(name.view());
            if (error.context == input_context::ordinary && site.scope->help_command())
                append("help");
            return text;
        }
        if (!site.field->uses_enum_aliases || !site.field->takes_value())
            return text;

        const auto where = position();
        for (const auto &choice : site.field->choices.view())
            for (const auto &name : choice.names.view())
                if (available(name.view(), where))
                    append(name.view());
        return text;
    }
};

inline std::string failure::format(const schema &root) const {
    auto offset = site;
    const diagnostic_formatter formatter{*this, resolve_site(root, offset)};
    if (root.commands().empty())
        return formatter.message();
    return std::format("{}: {}", formatter.command_path(), formatter.message());
}

} // namespace detail
} // namespace clap

template <typename Args, clap::settings Settings>
struct std::formatter<clap::parse_error<Args, Settings>> : std::formatter<std::string> {
    auto format(const clap::parse_error<Args, Settings> &error, auto &context) const {
        return std::formatter<std::string>::format(error.to_string(), context);
    }
};

#endif
