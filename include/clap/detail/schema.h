#ifndef CLAP_DETAIL_SCHEMA_H
#define CLAP_DETAIL_SCHEMA_H

#include <clap/annotations.h>
#include <clap/detail/annotations.h>
#include <clap/detail/argument.h>
#include <clap/settings.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
#include <vector>

namespace clap::detail {

// Structural, stable metadata for expansion statements, never a runtime interpreter table.
struct parse_binding {
    bool is_short;
    static_text name;
    argument::Action action;
    std::meta::info constant;
};

consteval auto parse_bindings(std::meta::info member, settings options) {
    std::vector<parse_binding> result;
    for (const auto &name : argument(member, options).names)
        result.push_back({name.is_short, static_text{name.name}, name.action, name.constant});
    return std::define_static_array(result);
}

// Keep ordered command or enumerator aliases together with their help description.
struct named_metadata {
    std::vector<std::string> names;
    std::string description;
};

// Obtain a declaration's identifier, using the primary template name for specializations.
consteval std::string_view declaration_identifier(std::meta::info declaration) {
    if (std::meta::has_identifier(declaration))
        return std::meta::identifier_of(declaration);
    if (std::meta::has_template_arguments(declaration))
        return std::meta::identifier_of(std::meta::template_of(declaration));
    return {};
}

// Infer command and enumerator text from identifiers in kebab-case, like implicit long names.
consteval std::string inferred_name(std::meta::info declaration, annotation_kind name_kind) {
    const auto identifier = declaration_identifier(declaration);
    if (name_kind == annotation_kind::command_name || name_kind == annotation_kind::enum_name)
        return to_kebab_case(identifier);
    return std::string(identifier);
}

// Collect command or enumerator aliases and descriptions using inference/replacement rules.
// Preserve declaration order.
consteval named_metadata read_named_metadata(std::meta::info declaration, annotation_kind name_kind) {
    named_metadata result;
    bool explicit_names = false;
    for (const auto &a : annotations{declaration}) {
        if (a.kind == annotation_kind::description) {
            result.description = a.text.view();
        } else if (a.kind == name_kind) {
            explicit_names = true;
            result.names.push_back(a.inferred ? inferred_name(declaration, name_kind) : std::string(a.text.view()));
        }
    }
    if (!explicit_names)
        result.names.push_back(inferred_name(declaration, name_kind));
    return result;
}

consteval void validate_named_metadata(std::meta::info declaration, annotation_kind name_kind) {
    const annotations values{declaration};
    bool explicit_name = false, inferred = false;
    for (const auto &a : values) {
        if (a.kind != annotation_kind::description && a.kind != name_kind)
            reject("clap: annotation is not applicable to this declaration", declaration);
        if (a.kind == name_kind) {
            explicit_name = true;
            inferred = inferred || a.inferred;
        }
    }
    if ((!explicit_name || inferred) && declaration_identifier(declaration).empty())
        reject("clap: name cannot be inferred; provide an explicit name", declaration);
    const auto metadata = read_named_metadata(declaration, name_kind);
    for (std::size_t i = 0; i < metadata.names.size(); ++i) {
        if (name_kind == annotation_kind::command_name && !valid_long_name(metadata.names[i]))
            reject("clap: invalid command name", declaration);
        for (std::size_t j = 0; j < i; ++j)
            if (metadata.names[i] == metadata.names[j])
                reject("clap: duplicate text alias", declaration);
    }
}

// Validate enum/enumerator annotation targets and uniqueness of all enumerator text aliases.
consteval void validate_enum(std::meta::info type) {
    const annotations type_annotations{type};
    if (!type_annotations.empty())
        reject("clap: annotation is not applicable to an enum type", type);
    std::vector<std::string> names;
    for (auto value : std::meta::enumerators_of(type)) {
        validate_named_metadata(value, annotation_kind::enum_name);
        const auto metadata = read_named_metadata(value, annotation_kind::enum_name);
        for (const auto &name : metadata.names) {
            if (std::ranges::find(names, name) != names.end())
                reject("clap: duplicate enum alias", value);
        }
        names.insert(names.end(), metadata.names.begin(), metadata.names.end());
    }
}

template <typename T>
inline constexpr bool argument_type_valid = requires { T{}; } && std::is_move_constructible_v<T>;

consteval void validate_schema(std::meta::info type, settings options = {}, bool root = true);

// Validate the command type, global settings and command-level metadata.
consteval void validate_command_type(std::meta::info type, settings options) {
    if (!std::meta::is_class_type(type) || std::meta::is_union_type(type) || !std::meta::is_aggregate_type(type) ||
        !std::meta::bases_of(type, std::meta::access_context::unchecked()).empty())
        reject("clap: command must be an aggregate without bases or unions", type);
    if (!std::meta::extract<bool>(std::meta::substitute(^^argument_type_valid, std::array{
                                                                                   type})))
        reject("clap: command requires value initialization and move construction", type);
    if (options.on_repeat != repeat_policy::last_wins && options.on_repeat != repeat_policy::error)
        reject("clap: invalid repetition policy", type);
    validate_named_metadata(type, annotation_kind::command_name);
}

// Collect argument fields in declaration order.
consteval std::vector<argument> collect_schema_fields(std::meta::info type, settings options) {
    std::vector<argument> fields;
    for (auto member : std::meta::nonstatic_data_members_of(type, std::meta::access_context::unchecked()))
        fields.emplace_back(member, options);
    return fields;
}

// Validate every selector alternative, including unselected commands.
consteval void validate_selector(const argument &field, settings options) {
    const auto alternatives = std::meta::template_arguments_of(std::meta::dealias(std::meta::type_of(field.member)));
    std::vector<std::string> command_names;
    bool monostate = false;
    for (std::size_t i = 0; i < alternatives.size(); ++i) {
        const auto child = std::meta::dealias(alternatives[i]);
        if (child == ^^std::monostate) {
            if (i != 0 || monostate)
                reject("clap: monostate must occur once as the first alternative", field.member);
            monostate = true;
            continue;
        }
        validate_schema(child, options, false);
        for (const auto &name : read_named_metadata(child, annotation_kind::command_name).names) {
            if (std::ranges::find(command_names, name) != command_names.end())
                reject("clap: duplicate command alias", field.member);
            command_names.push_back(name);
        }
    }
}

// Validate field layouts and nested schemas while collecting their bindings in declaration order.
consteval std::vector<argument::binding> validate_schema_fields(const std::vector<argument> &fields, settings options) {
    validate_positional_multiargs(fields);
    validate_optional_positional_args(fields);
    std::vector<argument::binding> names;
    bool optional_prefix = false, positional_prefix = false;
    for (const auto &field : fields) {
        field.validate();
        names.insert(names.end(), field.names.begin(), field.names.end());
        if (std::meta::is_enum_type(field.arg_type))
            validate_enum(field.arg_type);
        if (field.kind == argument::Kind::Selector) {
            if (optional_prefix)
                reject("clap: selector requires a required single positional prefix", field.member);
            validate_selector(field, options);
        } else if (field.kind == argument::Kind::Remainder && !positional_prefix) {
            if (std::ranges::any_of(fields, [](const auto &f) { return f.kind == argument::Kind::Named; }))
                reject("clap: named fields are unreachable after immediate remainder", field.member);
            // Built-ins may be unreachable too; unlike user fields this is allowed.
        }
        if (field.kind != argument::Kind::Named) {
            positional_prefix = true;
            optional_prefix = optional_prefix || field.requirement == argument::Requirement::Optional ||
                              field.appearance == argument::Appearance::Multiple;
        }
    }
    return names;
}

// Check built-in names and all bindings in the command's namespace.
consteval void validate_schema_names(std::meta::info type, settings options, bool root,
                                     std::vector<argument::binding> &names) {
    validate_builtin_names(options.help_names, options.help, names);
    validate_builtin_names(options.version_names, root && options.version.configured, names);
    validate_bindings(names, type);
}

// Validate a command aggregate and its full command tree, including unselected alternatives.
consteval void validate_schema(std::meta::info type, settings options, bool root) {
    validate_command_type(type, options);
    for (auto member : std::meta::members_of(type, std::meta::access_context::unchecked())) {
        const annotations member_annotations{member};
        if (std::meta::is_nonstatic_data_member(member)) {
            argument::validate_member(member);
        } else {
            for (const auto &a : member_annotations) {
                const bool command_metadata =
                    std::meta::is_type(member) && std::meta::is_class_type(member) &&
                    (a.kind == annotation_kind::description || a.kind == annotation_kind::command_name);
                if (!command_metadata)
                    reject("clap: annotation is not applicable to a non-argument member", member);
            }
        }
    }
    const auto fields = collect_schema_fields(type, options);
    auto names = validate_schema_fields(fields, options);
    validate_schema_names(type, options, root, names);
}

template <typename Args, settings Options>
inline constexpr bool valid_schema = [] consteval {
    validate_schema(^^Args, Options);
    return true;
}();

struct parse_field {
    std::meta::info member;
    std::size_t index;
    std::size_t position;
};

template <typename Args, settings Options>
consteval auto parse_fields() {
    constexpr auto count = std::meta::nonstatic_data_members_of(^^Args, std::meta::access_context::unchecked()).size();
    std::array<parse_field, count> result{};
    if constexpr (count != 0) {
        std::size_t index = 0;
        std::size_t position = 0;
        for (const auto &field : collect_schema_fields(^^Args, Options)) {
            result[index] = {field.member, index, position};
            ++index;
            if (field.kind != argument::Kind::Named)
                ++position;
        }
    }
    return result;
}

} // namespace clap::detail

#endif
