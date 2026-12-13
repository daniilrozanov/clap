#ifndef CLAP_HELP_H
#define CLAP_HELP_H

#include <clap/detail/help.h>
#include <clap/detail/schema.h>
#include <clap/detail/utils.h>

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

/**
 * Configure the default formatter's optional text blocks.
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
        detail::append_help_block(text, self.header(command, path));
        detail::append_help_block(text, self.usage(command, path));
        detail::append_help_block(text, self.description(command));
        detail::append_help_block(text, self.arguments_section(command));
        detail::append_help_block(text, self.options_section(command));
        detail::append_help_block(text, self.commands_section(command));
        detail::append_help_block(text, self.footer(command, path));
        return text;
    }

    /// Return the configured block before Usage.
    constexpr std::string header(const help_schema &, std::string_view) const {
        return std::string(options.header.view());
    }

    /// Format Usage in field declaration order with the canonical command path.
    constexpr std::string usage(this const auto &self, const help_schema &command, std::string_view path) {
        std::string text = "Usage: " + std::string(path);
        for (const auto &field : command.fields())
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

    /// Format the first spelling or positional label, with repetition and optionality.
    constexpr std::string field_usage(this const auto &self, const help_schema &command, const help_field &field) {
        auto text = field.named() ? self.option_spelling(command.bindings(field).front(), field)
                                  : std::string(field.value_name.view());
        if (field.multiple())
            text += "...";
        if (!field.required && field.min_items == 0)
            text = "[" + text + "]";
        return text;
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
};

} // namespace clap

#endif
