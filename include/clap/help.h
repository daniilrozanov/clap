#ifndef CLAP_HELP_H
#define CLAP_HELP_H

#include <clap/detail/help.h>
#include <clap/detail/schema.h>
#include <clap/detail/utils.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace clap {

/**
 * Read the selected command's resolved parser metadata.
 *
 * This aliases the parser's schema; no metadata is copied or inferred again.
 * Its names, description, fields, bindings, commands, and built-in accessors
 * work during constant evaluation and at runtime. Parser-owned records and
 * their text have static lifetime. Storage layout and construction are internal.
 * `help_heading()` returns optional verbatim text categorizing the command's
 * parent-list entry, not its own page.
 */
using help_schema = detail::schema;

/**
 * Read one field's resolved names, receiver properties, and documentation.
 *
 * Obtain its aliases with the owning help_schema's `bindings(field)` accessor.
 * `help_heading()` returns its resolved optional heading, including inherited
 * flatten defaults. An empty string is distinct from an absent heading.
 */
using help_field = detail::field_record;

/// Read one resolved option spelling and its action.
using help_binding = detail::binding_record;

/// Independently formatted names and description for one help entry.
struct help_item {
    std::string names;
    std::string description;
};

namespace usage {

/// Select how optional options appear in usage; required options always remain explicit.
enum class mode : std::uint8_t {
    /// Summarize optional options with the configured placeholder.
    summary,
    /// List each option separately using the selected spellings.
    expanded,
    /**
     * Combine optional, non-value-taking entries displayed as one short spelling in lexicographic order.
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
 * The help option, when reachable, follows declared options. A short-flag cluster,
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

namespace options {

/// Select the separator before a long option's value label in detail entries.
enum class value_separator : std::uint8_t {
    space,
    equals,
};

/// Configure the Options section independently of Usage and other detail sections.
struct options {
    /// Show all option categories, including the help option when reachable.
    bool show = true;

    /// Standard category's verbatim heading; nullopt omits its heading line.
    /// Explicit help_heading categories retain their annotated titles.
    detail::optional_text title = "Options:";

    /// Separator before a shared long-option label; short names use a space.
    value_separator long_value_separator = value_separator::space;
};

} // namespace options

/**
 * Configure the default formatter's text, layout, and visibility.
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

    /// Options section visibility, heading, and value-label style.
    options::options options{};

    /// Maximum bytes per Usage line or Options/Commands entry line, including indentation and spacing.
    /// Zero disables wrapping. Narrow detail lists put descriptions below names.
    std::size_t width = 80;

    /// Show all argument categories and positional entries.
    bool show_arguments = true;

    /// Show requiredness, repetition, counter, raw-tail, minimum-count and enum vector splitting markers.
    /// Descriptions and enum choices are independent of this setting.
    bool show_properties = true;
};

/**
 * Compose conventional help from an existing parser schema.
 *
 * Pass a constant instance as clap::parse's `Help` template argument, or call
 * the formatter directly with a schema and command path. Formatting is
 * constexpr-capable and returns owned text; runtime allocation failures propagate.
 * It reads metadata without constructing argument objects or evaluating their defaults.
 * Usage and Options omit the help option when a @ref clap::remainder captures
 * immediately, even though the schema retains the enabled help bindings.
 *
 * Derive from this type to replace individual steps. Composition calls methods
 * on the concrete formatter, so inherited steps honor overridden field, usage,
 * section, and command formatting. Qualified base calls reuse the default step.
 * A completely independent formatter may instead supply the same const call operator.
 *
 * The page order is header, usage, description, arguments, options, commands,
 * footer. Empty blocks are omitted. Each nonempty block is terminated with a
 * newline if necessary, with an additional newline between blocks. Other bytes,
 * including embedded nulls and existing newlines, are preserved in headings and
 * outside Usage and Options/Commands entry layout. Entry hooks return help_item values; each list
 * aligns descriptions after its longest rendered names and wraps to width.
 * Detail sections group independently by resolved help_heading: standard first,
 * then explicit categories in first-appearance order. Options and Commands
 * align and wrap independently per category. All categories use the concrete
 * section and entry hooks; usage retains expanded declaration order.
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

    /// Format Usage with named options before positional fields in each command.
    /// Generated child help shows required ancestor options and positionals before
    /// each selected command name. Only the target shows optional entries.
    /// Supplying a different path directly replaces the entire invocation prefix.
    /// Wrap between rendered entries, aligning continuations after the initial
    /// "Usage: " and command names before the first argument.
    /// If that prefix leaves no room, use up to two spaces of continuation indentation.
    /// Oversized entries wrap at whitespace or split to fit options.width.
    constexpr std::string usage(this const auto &self, const help_schema &command, std::string_view path) {
        std::vector<std::string> entries;
        if (command.parent && path == command.path.view()) {
            const auto append_path = [&](this const auto &visit, const help_schema &child) -> void {
                if (const auto *parent = child.parent) {
                    visit(*parent);
                    for (const auto &field : parent->fields())
                        if (field.named() && field.required)
                            entries.push_back(self.field_usage(*parent, field));
                    for (const auto &field : parent->fields())
                        if (field.kind == detail::field_kind::positional)
                            entries.push_back(self.field_usage(*parent, field));
                }
                if (entries.empty())
                    path = child.path.view();
                else
                    entries.emplace_back(child.names().front().view());
            };
            append_path(command);
        }
        const auto local = entries.size();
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
                if (selected.size() == 1 && selected.front().is_short && !selected.front().takes_value() &&
                    entry == "[-" + std::string(selected.front().name.view()) + "]") {
                    flags += selected.front().name.view();
                    return;
                }
            }
            entries.push_back(entry);
        };
        for (const auto &field : command.fields())
            if (field.named())
                append(command.bindings(field), field.required, [&] { return self.field_usage(command, field); });
        if (const auto bindings = visible_help_bindings(command); !bindings.empty())
            append(bindings, false, [&] { return self.builtin_usage(bindings); });

        if (summarized && !self.options.usage.placeholder.view().empty())
            entries.insert(entries.begin() + local, std::string(self.options.usage.placeholder.view()));
        if (!flags.empty()) {
            std::ranges::sort(flags);
            entries.insert(entries.begin() + local, "[-" + flags + "]");
        }
        for (const auto &field : command.fields())
            if (!field.named())
                entries.push_back(self.field_usage(command, field));
        return detail::usage_layout{.prefix = {"Usage: " + std::string(path)}}.render(entries, self.options.width);
    }

    /// Return the command's annotated description.
    constexpr std::string description(const help_schema &command) const {
        return std::string(command.description().view());
    }

    /// Format positional fields, including selectors and raw remainders.
    constexpr std::string arguments_section(this const auto &self, const help_schema &command) {
        if (!self.options.show_arguments)
            return {};
        auto fields = command.fields() | std::views::filter([](const auto &field) { return !field.named(); });
        std::string result;
        for (const auto heading : headings(fields, &help_field::help_heading)) {
            std::string text;
            for (const auto &field : fields) {
                if (field.help_heading() != heading)
                    continue;
                const auto item = self.field(command, field);
                text += "  " + item.names;
                if (!item.description.empty())
                    text += " " + item.description;
                text += '\n';
            }
            detail::append_block(result, self.section(heading.value_or("Arguments:"), text));
        }
        return result;
    }

    /// Format named categories; the help option follows standard-category user fields.
    constexpr std::string options_section(this const auto &self, const help_schema &command) {
        if (!self.options.options.show)
            return {};
        const auto bindings = visible_help_bindings(command);
        auto fields = command.fields() | std::views::filter(&help_field::named);
        std::string result;
        for (const auto heading : headings(fields, &help_field::help_heading)) {
            std::vector<help_item> items;
            for (const auto &field : fields)
                if (field.help_heading() == heading)
                    items.push_back(self.field(command, field));
            if (!heading && !bindings.empty())
                items.push_back(self.builtin(bindings, "Show help"));
            const auto text = self.items(items);
            const auto title = heading ? heading : self.options.options.title.view();
            detail::append_block(result, title ? self.section(*title, text) : text);
        }
        return result;
    }

    /// Align rendered name/description pairs and wrap each line to options.width.
    /// Wrap at spaces where possible, splitting longer words to keep the limit.
    constexpr std::string items(std::span<const help_item> entries) const {
        std::size_t names_width = 0;
        for (const auto &entry : entries)
            names_width = std::max(names_width, detail::text_layout{entry.names}.width());
        std::string text;
        for (const auto &entry : entries)
            text += detail::item_layout{.names = {entry.names}, .description = {entry.description}}.render(
                options.width, names_width);
        return text;
    }

    /// Format child categories; the enabled target-help command follows standard-category children.
    constexpr std::string commands_section(this const auto &self, const help_schema &command) {
        std::string result;
        for (const auto heading :
             headings(command.commands(), [](const auto &entry) { return entry.child->help_heading(); })) {
            std::vector<help_item> items;
            for (const auto &entry : command.commands())
                if (entry.child->help_heading() == heading)
                    items.push_back(self.command_entry(*entry.child));
            if (!heading && command.help_command())
                items.push_back(
                    {.names = "help [COMMAND...]", .description = "Show help for this command or a subcommand"});
            detail::append_block(result, self.section(heading.value_or("Commands:"), self.items(items)));
        }
        return result;
    }

    /// Return the configured block after all command sections.
    constexpr std::string footer(const help_schema &, std::string_view) const {
        return std::string(options.footer.view());
    }

    /// Prefix nonempty entries with the verbatim heading and a newline; omit empty sections.
    constexpr std::string section(std::string_view title, std::string_view entries) const {
        if (entries.empty())
            return {};
        return std::string(title) + "\n" + std::string(entries);
    }

    /// Format one field entry; command must own the field's binding range.
    /// Named entries share a label after the last value-taking alias.
    /// Long-only entries reserve the short-alias column.
    constexpr help_item field(this const auto &self, const help_schema &command, const help_field &field) {
        help_item item;
        if (field.named()) {
            const auto bindings = command.bindings(field);
            item.names = name_prefix(bindings);
            for (const auto i : std::views::indices(bindings.size())) {
                if (i)
                    item.names += ", ";
                item.names += self.option_spelling(bindings[i], field);
                if (i + 1 == field.bindings.value_end) {
                    item.names += !bindings[i].is_short && self.options.options.long_value_separator ==
                                                               clap::options::value_separator::equals
                                      ? '='
                                      : ' ';
                    item.names += field.value_name.view();
                }
            }
        } else {
            item.names = self.field_usage(command, field);
        }
        item.description = self.field_details(field);
        return item;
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
                if (bindings[i].takes_value())
                    text += " " + std::string(field.value_name.view());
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

    /// Format selected help spellings as an optional usage entry.
    constexpr std::string builtin_usage(this const auto &self, std::span<const help_binding> bindings) {
        const auto selected = self.usage_bindings(bindings);
        std::string text = "[";
        for (const auto i : std::views::indices(selected.size())) {
            if (i)
                text += " | ";
            text += detail::option_spelling(selected[i]);
        }
        return text + "]";
    }

    /// Format one option name; field and field_usage place its value label.
    constexpr std::string option_spelling(const help_binding &binding, const help_field &) const {
        return detail::option_spelling(binding);
    }

    /// Format receiver properties, the field description, and choices for built-in enum conversion.
    /// Omit aliases containing a null byte or a delimiter that always splits or reroutes the token.
    /// Mark positional aliases that require `--` to disable option recognition or splitting.
    /// Quote empty aliases and aliases containing ASCII whitespace, double quotes or backslashes.
    /// Show spaces as `\x20` so wrapping preserves them.
    constexpr std::string field_details(const help_field &field) const {
        std::string text;
        if (options.show_properties) {
            text = field.required || field.min_items != 0 ? "(required)" : "(optional)";
            if (field.kind == detail::field_kind::counter)
                text += " (counter)";
            if (field.multiple())
                text += field.kind == detail::field_kind::remainder ? " (raw tail)" : " (repeatable)";
            if (field.is_enum && field.multiple() && field.kind != detail::field_kind::remainder) {
                if (!field.choice_delimiter)
                    text += " (one per token)";
                else
                    text += " (split on " + quoted(field.delimiter.view()) +
                            (field.split_before_separator_only ? " before --)" : ")");
            }
            if (field.min_items != 0)
                text +=
                    " (minimum " + detail::to_decimal(field.min_items) + (field.min_items == 1 ? " item)" : " items)");
        }
        if (!field.description.view().empty()) {
            if (!text.empty())
                text += "  ";
            text += field.description.view();
        }
        if (field.uses_enum_aliases && field.takes_value()) {
            if (!text.empty())
                text += '\n';
            text += "    Choices:";
            // A later split element can begin with '-' without making its token an option.
            const auto position =
                field.delimiter.size ? detail::fragment_position::interior : detail::fragment_position::whole_token;
            for (const auto &choice : field.choices.view()) {
                const auto before = text.size();
                for (const auto &name : choice.names.view()) {
                    const auto alias = name.view();
                    const auto availability = field.availability(alias, position);
                    if (availability == detail::choice_availability::never)
                        continue;
                    text += ' ';
                    if (alias.empty() || alias.contains(' ') || alias.find_first_of(escapes) != std::string_view::npos)
                        text += quoted(alias);
                    else
                        text += alias;
                    if (availability == detail::choice_availability::after_separator)
                        text += " (after -- only)";
                }
                if (text.size() != before && !choice.description.view().empty())
                    text += " (" + std::string(choice.description.view()) + ")";
            }
        }
        return text;
    }

    /// Format the help option's names and description.
    constexpr help_item builtin(std::span<const help_binding> bindings, std::string_view description) const {
        help_item item;
        item.names = name_prefix(bindings);
        for (const auto i : std::views::indices(bindings.size())) {
            if (i)
                item.names += ", ";
            item.names += detail::option_spelling(bindings[i]);
        }
        item.description = description;
        return item;
    }

    /// Format one child command's aliases and description.
    constexpr help_item command_entry(const help_schema &command) const {
        help_item item;
        const auto names = command.names();
        for (const auto i : std::views::indices(names.size())) {
            if (i)
                item.names += ", ";
            item.names += names[i].view();
        }
        item.description = command.description().view();
        return item;
    }

private:
    static constexpr std::string_view escapes = "\t\n\r\f\v\"\\";
    static constexpr std::string_view escape_codes = "tnrfv\"\\";

    static constexpr std::string quoted(std::string_view value) {
        std::string text = "\"";
        for (const char c : value) {
            if (c == ' ') {
                text += "\\x20";
            } else if (const auto pos = escapes.find(c); pos != std::string_view::npos) {
                text += '\\';
                text += escape_codes[pos];
            } else {
                text += c;
            }
        }
        return text + '"';
    }

    static constexpr std::span<const help_binding> visible_help_bindings(const help_schema &command) {
        const auto fields = command.fields();
        if (!fields.empty() && fields.front().kind == detail::field_kind::remainder)
            return {};
        return command.help_bindings();
    }

    static constexpr auto headings(auto entries, auto projection) {
        std::vector<std::optional<std::string_view>> result{std::nullopt};
        for (const auto &entry : entries) {
            const auto heading = std::invoke(projection, entry);
            if (heading && std::ranges::find(result, heading) == result.end())
                result.push_back(heading);
        }
        return result;
    }

    static constexpr std::string name_prefix(std::span<const help_binding> bindings) {
        return std::ranges::any_of(bindings, &help_binding::is_short) ? "" : "    ";
    }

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
