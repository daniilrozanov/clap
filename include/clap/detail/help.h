#ifndef CLAP_DETAIL_HELP_H
#define CLAP_DETAIL_HELP_H

#include <clap/annotations.h>
#include <clap/detail/schema.h>
#include <clap/detail/utils.h>

#include <cstddef>
#include <meta>
#include <ranges>
#include <span>
#include <string>
#include <string_view>

namespace clap::detail {

consteval static_text child_path(static_text parent, const schema &child) {
    return static_text{std::string(parent.view()) + " " + std::string(child.names().front().view())};
}

consteval std::string option_spelling(const binding_record &binding, const field_record &field) {
    std::string result = (binding.is_short ? "-" : "--") + std::string(binding.name.view());
    if (binding.action == binding_action::value)
        result += " " + std::string(field.value_name.view());
    return result;
}

consteval std::string field_usage(const schema &command, const field_record &field) {
    auto text =
        field.named() ? option_spelling(command.bindings(field).front(), field) : std::string(field.value_name.view());
    if (field.multiple())
        text += "...";
    if (!field.required && field.min_items == 0)
        text = "[" + text + "]";
    return text;
}

consteval void append_field_details(std::string &text, const field_record &field) {
    text += field.required || field.min_items != 0 ? " (required)" : " (optional)";
    if (field.kind == field_kind::counter)
        text += " (counter)";
    if (field.multiple())
        text += field.kind == field_kind::remainder ? " (raw tail)" : " (repeatable)";
    if (field.min_items != 0)
        text += " (minimum " + to_decimal(field.min_items) + (field.min_items == 1 ? " item)" : " items)");
    if (!field.description.view().empty())
        text += "  " + std::string(field.description.view());
    text += "\n";
    if (std::meta::is_enum_type(field.value_type)) {
        text += "    Choices:";
        for (const auto &choice : field.choices.view()) {
            for (const auto &name : choice.metadata.names.view())
                text += " " + std::string(name.view());
            if (!choice.metadata.description.view().empty())
                text += " (" + std::string(choice.metadata.description.view()) + ")";
        }
        text += "\n";
    }
}

consteval void append_builtin_help(std::string &text, std::span<const binding_record> bindings,
                                   std::string_view description) {
    if (bindings.empty())
        return;
    text += "  ";
    for (const auto i : std::views::indices(bindings.size())) {
        if (i)
            text += ", ";
        text += (bindings[i].is_short ? "-" : "--") + std::string(bindings[i].name.view());
    }
    text += "  ";
    text += description;
    text += "\n";
}

// Generate only schema-derived text; member initializers are never evaluated here.
consteval static_text make_help(const schema &command, static_text path) {
    std::string text = "Usage: " + std::string(path.view());
    for (const auto &field : command.fields())
        text += " " + field_usage(command, field);
    text += "\n";
    if (!command.description().view().empty())
        text += "\n" + std::string(command.description().view()) + "\n";

    std::string positions;
    std::string names;
    std::string commands;
    for (const auto &field : command.fields()) {
        if (field.named()) {
            names += "  ";
            bool first = true;
            for (const auto &binding : command.bindings(field)) {
                if (!first)
                    names += ", ";
                first = false;
                names += option_spelling(binding, field);
            }
            append_field_details(names, field);
        } else {
            positions += "  " + field_usage(command, field);
            append_field_details(positions, field);
        }
    }
    for (const auto &entry : command.commands()) {
        commands += "  ";
        bool first = true;
        for (const auto &name : entry.child->names()) {
            if (!first)
                commands += ", ";
            first = false;
            commands += name.view();
        }
        if (!entry.child->description().view().empty())
            commands += "  " + std::string(entry.child->description().view());
        commands += "\n";
    }
    if (command.help_command())
        commands += "  help [COMMAND...]  Show help for this command or a subcommand\n";
    append_builtin_help(names, command.help_bindings(), "Show help");
    append_builtin_help(names, command.version_bindings(), "Show version");
    if (!positions.empty())
        text += "\nArguments:\n" + positions;
    if (!names.empty())
        text += "\nOptions:\n" + names;
    if (!commands.empty())
        text += "\nCommands:\n" + commands;
    return static_text{text};
}

} // namespace clap::detail

#endif
