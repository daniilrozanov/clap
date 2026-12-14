#ifndef CLAP_HELP_H
#define CLAP_HELP_H

#include <clap/detail/help.h>
#include <clap/detail/schema.h>
#include <clap/detail/utils.h>

#include <algorithm>
#include <cstdint>
#include <ranges>
#include <span>
#include <string>
#include <string_view>

namespace clap {

/**
 * Read the selected command's resolved parser metadata.
 *
 * This aliases the parser's schema; no metadata is copied or inferred again.
 * Its names, description, fields, bindings, commands, and built-in accessors
 * work during constant evaluation and at runtime. Parser-owned records and
 * their text have static lifetime. Storage layout and construction are internal.
 */
using help_schema = detail::schema;

/**
 * Read one field's resolved names, receiver properties, and documentation.
 *
 * Obtain its aliases with the owning help_schema's `bindings(field)` accessor.
 */
using help_field = detail::field_record;

/// Read one resolved option spelling and its action.
using help_binding = detail::binding_record;

namespace usage {

/// Select how optional options appear in usage; required options always remain explicit.
enum class mode : std::uint8_t {
    /// Summarize optional options with the configured placeholder.
    summary,
    /// List each option separately using the selected spellings.
    expanded,
    /**
     * Combine optional, non-value-taking entries displayed as one short spelling.
     *
     * Alias-choice groups remain intact. Customized entries join the cluster
     * only if they still render exactly as `[-x]`.
     */
    clustered,
};

/// Select option spellings for usage without changing the Options section.
enum class names : std::uint8_t {
    /// Use the first declared spelling.
    first,
    /// Use the first short spelling, falling back to the first declared spelling.
    prefer_short,
    /// Use the first long spelling, falling back to the first declared spelling.
    prefer_long,
    /// Show every spelling in declaration order as alternatives for an occurrence.
    all,
};

/**
 * Configure schema-generated usage independently of help's other sections.
 *
 * Named options precede positional fields, whose declaration order is preserved.
 * Enabled help/version options follow declared options. A short-flag cluster,
 * when present, precedes the individually displayed options.
 * Defaults expand options using their first spellings without clustering.
 * These structural settings may be copied from minimal, detailed, or compact and modified.
 */
struct options {
    /// Summarize, list, or cluster optional options.
    usage::mode mode = usage::mode::expanded;

    /// Select names before deciding whether an entry can join a short-flag cluster.
    usage::names names = usage::names::first;

    /// Verbatim summary of optional options; omitted when there are none.
    /// Used only in summary mode. Empty text suppresses the summary.
    detail::static_text placeholder{"[OPTIONS]"};
};

/// Ready-made usage settings; copy a constant to customize individual fields.
inline constexpr options minimal{.mode = mode::summary};
inline constexpr options detailed{.names = names::all};
inline constexpr options compact{.mode = mode::clustered, .names = names::prefer_short};

} // namespace usage

/**
 * Configure the default formatter's text blocks and usage.
 *
 * Text is promoted to static storage at compile time. For example:
 * `clap::help_options{.footer = {"Documentation: example.org/manual"}}`.
 * These structural settings can be stored in a formatter passed to clap::parse.
 */
struct help_options {
    /// Text before Usage; empty by default.
    detail::static_text header{};

    /// Text after all command sections; empty by default.
    detail::static_text footer{};

    /// Usage rendering settings, including the presets in clap::usage.
    usage::options usage{};
};

/**
 * Compose conventional help from an existing parser schema.
 *
 * Pass a constant instance as clap::parse's `Help` template argument, or call
 * the formatter directly with a schema and command path. Formatting is
 * constexpr-capable and returns owned text; runtime allocation failures propagate.
 * It reads metadata without constructing argument objects or evaluating their defaults.
 *
 * Derive from this type to replace individual steps. Composition calls methods
 * on the concrete formatter, so inherited steps honor overridden field, usage,
 * section, and command formatting. Qualified base calls reuse the default step.
 * A completely independent formatter may instead supply the same const call operator.
 *
 * The page order is header, usage, description, arguments, options, commands,
 * footer. Empty blocks are omitted. Each nonempty block is terminated with a
 * newline if necessary, with an additional newline between blocks. Other bytes,
 * including embedded nulls and existing newlines, are preserved. Entry hooks
 * return text including their line breaks; sections concatenate entries verbatim.
 */
struct default_help {
    help_options options{};

    /// Assemble the selected command's help using the supplied canonical path.
    constexpr std::string operator()(this const auto &self, const help_schema &command, std::string_view path) {
        std::string text;
        detail::append_block(text, self.header(command, path));
        detail::append_block(text, self.usage(command, path));
        detail::append_block(text, self.description(command));
        detail::append_block(text, self.arguments_section(command));
        detail::append_block(text, self.options_section(command));
        detail::append_block(text, self.commands_section(command));
        detail::append_block(text, self.footer(command, path));
        return text;
    }

    /// Return the configured block before Usage.
    constexpr std::string header(const help_schema &, std::string_view) const {
        return std::string(options.header.view());
    }

    /// Format Usage with named options before positional fields and the canonical command path.
    constexpr std::string usage(this const auto &self, const help_schema &command, std::string_view path) {
        std::string entries;
        std::string flags;
        bool summarized = false;
        const auto append = [&](std::span<const help_binding> bindings, bool required, auto render) {
            if (self.options.usage.mode == usage::mode::summary && !required) {
                summarized = true;
                return;
            }
            auto entry = render();
            if (self.options.usage.mode == usage::mode::clustered && !required) {
                const auto selected = self.usage_bindings(bindings);
                if (selected.size() == 1 && selected.front().is_short &&
                    selected.front().action != detail::binding_action::value &&
                    entry == "[-" + std::string(selected.front().name.view()) + "]") {
                    flags += selected.front().name.view();
                    return;
                }
            }
            entries += " " + entry;
        };
        for (const auto &field : command.fields())
            if (field.named())
                append(command.bindings(field), field.required, [&] { return self.field_usage(command, field); });
        const std::span<const help_binding> builtins[]{command.help_bindings(), command.version_bindings()};
        for (const auto bindings : builtins)
            if (!bindings.empty())
                append(bindings, false, [&] { return self.builtin_usage(bindings); });

        std::string text = "Usage: " + std::string(path);
        if (summarized && !self.options.usage.placeholder.view().empty())
            text += " " + std::string(self.options.usage.placeholder.view());
        if (!flags.empty())
            text += " [-" + flags + "]";
        text += entries;
        for (const auto &field : command.fields())
            if (!field.named())
                text += " " + self.field_usage(command, field);
        return text + "\n";
    }

    /// Return the command's annotated description.
    constexpr std::string description(const help_schema &command) const {
        return std::string(command.description().view());
    }

    /// Format positional fields, including selectors and raw remainders.
    constexpr std::string arguments_section(this const auto &self, const help_schema &command) {
        std::string text;
        for (const auto &field : command.fields())
            if (!field.named())
                text += self.field(command, field);
        return self.section("Arguments", text);
    }

    /// Format named fields followed by the selected command's enabled built-ins.
    constexpr std::string options_section(this const auto &self, const help_schema &command) {
        std::string text;
        for (const auto &field : command.fields())
            if (field.named())
                text += self.field(command, field);
        text += self.builtin(command.help_bindings(), "Show help");
        text += self.builtin(command.version_bindings(), "Show version");
        return self.section("Options", text);
    }

    /// Format child commands and the built-in target-help command when enabled.
    constexpr std::string commands_section(this const auto &self, const help_schema &command) {
        std::string text;
        for (const auto &entry : command.commands())
            text += self.command_entry(*entry.child);
        if (command.help_command())
            text += "  help [COMMAND...]  Show help for this command or a subcommand\n";
        return self.section("Commands", text);
    }

    /// Return the configured block after all command sections.
    constexpr std::string footer(const help_schema &, std::string_view) const {
        return std::string(options.footer.view());
    }

    /// Prefix nonempty entries with a heading; omit a section with no entries.
    constexpr std::string section(std::string_view title, std::string_view entries) const {
        if (entries.empty())
            return {};
        return std::string(title) + ":\n" + std::string(entries);
    }

    /// Format one field entry; command must own the field's binding range.
    constexpr std::string field(this const auto &self, const help_schema &command, const help_field &field) {
        std::string text = "  ";
        if (field.named()) {
            const auto bindings = command.bindings(field);
            for (const auto i : std::views::indices(bindings.size())) {
                if (i)
                    text += ", ";
                text += self.option_spelling(bindings[i], field);
            }
        } else {
            text += self.field_usage(command, field);
        }
        return text + self.field_details(field);
    }

    /**
     * Format selected option spellings or a positional label with optionality and repetition.
     *
     * Multiple spellings are separated by ` | `, enclosed in square brackets for
     * optional fields or parentheses for required fields. Each spelling carries
     * a value label only when its action consumes input.
     * Named collections repeat the whole bracketed occurrence; positional
     * collections keep their ellipsis with the label.
     */
    constexpr std::string field_usage(this const auto &self, const help_schema &command, const help_field &field) {
        if (field.named()) {
            std::string text;
            const auto bindings = self.usage_bindings(command.bindings(field));
            for (const auto i : std::views::indices(bindings.size())) {
                if (i)
                    text += " | ";
                text += self.option_spelling(bindings[i], field);
            }
            if (!field.required)
                text = "[" + text + "]";
            else if (bindings.size() > 1)
                text = "(" + text + ")";
            if (field.multiple())
                text += "...";
            return text;
        }
        auto text = std::string(field.value_name.view());
        if (field.multiple())
            text += "...";
        if (!field.required && field.min_items == 0)
            text = "[" + text + "]";
        return text;
    }

    /// Format selected spellings of an enabled built-in request as an optional usage entry.
    constexpr std::string builtin_usage(this const auto &self, std::span<const help_binding> bindings) {
        const auto selected = self.usage_bindings(bindings);
        std::string text = "[";
        for (const auto i : std::views::indices(selected.size())) {
            if (i)
                text += " | ";
            text += (selected[i].is_short ? "-" : "--") + std::string(selected[i].name.view());
        }
        return text + "]";
    }

    /// Format one option alias, adding a value label only for a value-taking action.
    constexpr std::string option_spelling(const help_binding &binding, const help_field &field) const {
        std::string text = (binding.is_short ? "-" : "--") + std::string(binding.name.view());
        if (binding.action == detail::binding_action::value)
            text += " " + std::string(field.value_name.view());
        return text;
    }

    /// Format receiver properties, the field description, and annotated enum choices.
    constexpr std::string field_details(const help_field &field) const {
        std::string text = field.required || field.min_items != 0 ? " (required)" : " (optional)";
        if (field.kind == detail::field_kind::counter)
            text += " (counter)";
        if (field.multiple())
            text += field.kind == detail::field_kind::remainder ? " (raw tail)" : " (repeatable)";
        if (field.min_items != 0)
            text += " (minimum " + detail::to_decimal(field.min_items) + (field.min_items == 1 ? " item)" : " items)");
        if (!field.description.view().empty())
            text += "  " + std::string(field.description.view());
        text += "\n";
        if (field.is_enum) {
            text += "    Choices:";
            for (const auto &choice : field.choices.view()) {
                for (const auto &name : choice.names.view())
                    text += " " + std::string(name.view());
                if (!choice.description.view().empty())
                    text += " (" + std::string(choice.description.view()) + ")";
            }
            text += "\n";
        }
        return text;
    }

    /// Format a built-in option entry, or no entry when its bindings are empty.
    constexpr std::string builtin(std::span<const help_binding> bindings, std::string_view description) const {
        if (bindings.empty())
            return {};
        std::string text = "  ";
        for (const auto i : std::views::indices(bindings.size())) {
            if (i)
                text += ", ";
            text += (bindings[i].is_short ? "-" : "--") + std::string(bindings[i].name.view());
        }
        return text + "  " + std::string(description) + "\n";
    }

    /// Format one child command's aliases and description.
    constexpr std::string command_entry(const help_schema &command) const {
        std::string text = "  ";
        const auto names = command.names();
        for (const auto i : std::views::indices(names.size())) {
            if (i)
                text += ", ";
            text += names[i].view();
        }
        if (!command.description().view().empty())
            text += "  " + std::string(command.description().view());
        return text + "\n";
    }

private:
    constexpr std::span<const help_binding> usage_bindings(std::span<const help_binding> bindings) const {
        if (options.usage.names == usage::names::all)
            return bindings;
        if (options.usage.names == usage::names::prefer_short || options.usage.names == usage::names::prefer_long) {
            const auto found =
                std::ranges::find(bindings, options.usage.names == usage::names::prefer_short, &help_binding::is_short);
            if (found != bindings.end())
                return {&*found, 1};
        }
        return bindings.first(1);
    }
};

} // namespace clap

#endif
