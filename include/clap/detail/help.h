#ifndef CLAP_DETAIL_HELP_H
#define CLAP_DETAIL_HELP_H

#include <clap/annotations.h>
#include <clap/argument.h>
#include <clap/detail/schema.h>
#include <clap/settings.h>

#include <cstddef>
#include <meta>
#include <string>
#include <string_view>
#include <variant>

namespace clap::detail {

consteval static_text canonical_name(std::meta::info type) {
    return static_text{
        read_named_metadata(std::meta::dealias(type), annotation_kind::command_name).names.front()};
}

consteval static_text child_path(static_text parent, std::meta::info child) {
    return static_text{std::string(parent.view()) + " " +
                       std::string(canonical_name(child).view())};
}

consteval std::string option_spelling(const argument::binding &name, const argument &field) {
    std::string result = (name.is_short ? "-" : "--") + name.name;
    if (name.action == argument::Action::Value)
        result += " " + field.value_name;
    return result;
}

consteval std::string field_usage(const argument &field) {
    auto text = field.kind == argument::Kind::Named ? option_spelling(field.names.front(), field)
                                                    : field.value_name;
    if (field.appearance == argument::Appearance::Multiple)
        text += "...";
    if (field.requirement == argument::Requirement::Optional)
        text = "[" + text + "]";
    return text;
}

consteval void append_field_details(std::string &text, const argument &field) {
    text += field.requirement == argument::Requirement::Required ? " (required)" : " (optional)";
    if (field.is_count_annotated)
        text += " (counter)";
    if (field.appearance == argument::Appearance::Multiple)
        text += field.kind == argument::Kind::Remainder ? " (raw tail)" : " (repeatable)";
    if (!field.description.empty())
        text += "  " + field.description;
    text += "\n";
    if (std::meta::is_enum_type(field.arg_type)) {
        text += "    Choices:";
        for (auto value : std::meta::enumerators_of(field.arg_type)) {
            const auto metadata = read_named_metadata(value, annotation_kind::enum_name);
            for (const auto &name : metadata.names)
                text += " " + name;
            if (!metadata.description.empty())
                text += " (" + metadata.description + ")";
        }
        text += "\n";
    }
}

consteval void append_builtin_help(std::string &text, builtin_names names,
                                   std::string_view description) {
    text += "  ";
    for (std::size_t i = 0; i < names.size; ++i) {
        if (i)
            text += ", ";
        const auto &name = names.data[i];
        text += name.is_short ? "-" + std::string(1, name.short_name)
                              : "--" + std::string(name.long_name.view());
    }
    text += "  ";
    text += description;
    text += "\n";
}

// Generate only schema-derived text; member initializers are never evaluated here.
consteval static_text make_help(std::meta::info type, settings options, static_text path,
                                bool root) {
    const auto metadata = read_named_metadata(type, annotation_kind::command_name);
    const auto fields = collect_schema_fields(type, options);
    std::string text = "Usage: " + std::string(path.view());
    for (const auto &field : fields)
        text += " " + field_usage(field);
    text += "\n";
    if (!metadata.description.empty())
        text += "\n" + metadata.description + "\n";

    std::string positions, names, commands;
    for (const auto &field : fields) {
        if (field.kind == argument::Kind::Named) {
            names += "  ";
            bool first = true;
            for (const auto &name : field.names) {
                if (!first)
                    names += ", ";
                first = false;
                names += option_spelling(name, field);
            }
            append_field_details(names, field);
        } else {
            positions += "  " + field_usage(field);
            append_field_details(positions, field);
        }
        if (field.kind == argument::Kind::Selector) {
            for (auto child : std::meta::template_arguments_of(
                     std::meta::dealias(std::meta::type_of(field.member)))) {
                child = std::meta::dealias(child);
                if (child == ^^std::monostate)
                    continue;
                const auto child_metadata =
                    read_named_metadata(child, annotation_kind::command_name);
                commands += "  ";
                bool first = true;
                for (const auto &name : child_metadata.names) {
                    if (!first)
                        commands += ", ";
                    first = false;
                    commands += name;
                }
                if (!child_metadata.description.empty())
                    commands += "  " + child_metadata.description;
                commands += "\n";
            }
        }
    }
    if (options.help)
        append_builtin_help(names, options.help_names, "Show help");
    if (root && options.version.configured)
        append_builtin_help(names, options.version_names, "Show version");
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
