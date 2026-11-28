#ifndef CLAP_CLAP_H
#define CLAP_CLAP_H

#include <clap/annotations.h>
#include <clap/argument.h>
#include <clap/settings.h>

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <expected>
#include <meta>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace clap {

// Represent a terminal help outcome whose generated text has static lifetime.
struct help_request {
    std::string_view text;
};

// Represent a terminal version outcome with its own copy of the configured text.
struct version_request {
    std::string text;
};

enum class parse_errc {
    unknown_option,
    missing_value,
    unexpected_value,
    invalid_value,
    repeated_argument,
    unexpected_argument,
    unknown_command,
    missing_required_argument,
    missing_command,
};

// Describe an input error with owned diagnostic text and an optional original token index.
struct parse_error {
    parse_errc code;
    std::string message;
    std::optional<std::size_t> argument_index;
};

template <typename Args>
using parse_result = std::expected<std::variant<Args, help_request, version_request>, parse_error>;

namespace detail {

// Keep ordered command or enumerator aliases together with their help description.
struct named_metadata {
    std::vector<std::string> names;
    std::string description;
};

// Obtain a declaration's identifier, using the primary template name for specializations.
// Require an explicit alias when no identifier can be inferred.
consteval std::string_view declaration_identifier(std::meta::info declaration) {
    if (std::meta::has_identifier(declaration))
        return std::meta::identifier_of(declaration);
    if (std::meta::has_template_arguments(declaration))
        return std::meta::identifier_of(std::meta::template_of(declaration));
    reject("clap: name cannot be inferred; provide an explicit name", declaration);
    return {};
}

// Collect command or enumerator aliases and descriptions using inference/replacement rules.
// Preserve declaration order and reject invalid command names or duplicate aliases.
consteval named_metadata read_named_metadata(std::meta::info declaration,
                                             annotation_kind name_kind) {
    named_metadata result;
    bool explicit_names = false;
    for (const auto &a : read_annotations(declaration)) {
        if (a.kind == annotation_kind::description) {
            result.description = a.text.view();
        } else if (a.kind == name_kind) {
            explicit_names = true;
            result.names.push_back(a.inferred
                                       ? name_kind == annotation_kind::command_name
                                             ? to_kebab_case(declaration_identifier(declaration))
                                             : std::string(declaration_identifier(declaration))
                                       : std::string(a.text.view()));
        } else {
            reject("clap: annotation is not applicable to this declaration", declaration);
        }
    }
    if (!explicit_names)
        result.names.push_back(name_kind == annotation_kind::command_name
                                   ? to_kebab_case(declaration_identifier(declaration))
                                   : std::string(declaration_identifier(declaration)));
    for (std::size_t i = 0; i < result.names.size(); ++i) {
        if (name_kind == annotation_kind::command_name && !valid_long_name(result.names[i]))
            reject("clap: invalid command name", declaration);
        for (std::size_t j = 0; j < i; ++j)
            if (result.names[i] == result.names[j])
                reject("clap: duplicate text alias", declaration);
    }
    return result;
}

// Validate enum/enumerator annotation targets and uniqueness of all enumerator text aliases.
consteval void validate_enum(std::meta::info type) {
    if (!read_annotations(type).empty())
        reject("clap: annotation is not applicable to an enum type", type);
    std::vector<std::string> names;
    for (auto value : std::meta::enumerators_of(type)) {
        for (const auto &name : read_named_metadata(value, annotation_kind::enum_name).names) {
            if (std::ranges::find(names, name) != names.end())
                reject("clap: duplicate enum alias", value);
            names.push_back(name);
        }
    }
}

template <typename T>
inline constexpr bool argument_type_valid = requires { T{}; } && std::is_move_constructible_v<T>;

consteval void validate_schema(std::meta::info type, settings options = {}, bool root = true);

// Validate the command type, global settings and command-level metadata.
consteval void validate_command_type(std::meta::info type, settings options) {
    if (!std::meta::is_class_type(type) || std::meta::is_union_type(type) ||
        !std::meta::is_aggregate_type(type) ||
        !std::meta::bases_of(type, std::meta::access_context::unchecked()).empty())
        reject("clap: command must be an aggregate without bases or unions", type);
    if (!std::meta::extract<bool>(std::meta::substitute(^^argument_type_valid, std::array{
                                                                                   type})))
        reject("clap: command requires value initialization and move construction", type);
    if (options.on_repeat != repeat_policy::last_wins && options.on_repeat != repeat_policy::error)
        reject("clap: invalid repetition policy", type);
    (void)read_named_metadata(type, annotation_kind::command_name);
}

// Collect argument fields and check annotations on other members.
consteval std::vector<argument> collect_schema_fields(std::meta::info type, settings options) {
    std::vector<argument> fields;
    for (auto member : std::meta::members_of(type, std::meta::access_context::unchecked())) {
        if (std::meta::is_nonstatic_data_member(member)) {
            fields.emplace_back(member, options);
        } else {
            for (const auto &a : read_annotations(member)) {
                const bool command_metadata = std::meta::is_type(member) &&
                                              std::meta::is_class_type(member) &&
                                              (a.kind == annotation_kind::description ||
                                               a.kind == annotation_kind::command_name);
                if (!command_metadata)
                    reject("clap: annotation is not applicable to a non-argument member", member);
            }
        }
    }
    return fields;
}

// Validate every selector alternative, including unselected commands.
consteval void validate_selector(const argument &field, settings options) {
    const auto alternatives =
        std::meta::template_arguments_of(std::meta::dealias(std::meta::type_of(field.member)));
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
consteval std::vector<argument::binding> validate_schema_fields(const std::vector<argument> &fields,
                                                                settings options) {
    validate_positional_multiargs(fields);
    validate_optional_positional_args(fields);
    std::vector<argument::binding> names;
    bool optional_prefix = false, positional_prefix = false;
    for (const auto &field : fields) {
        names.insert(names.end(), field.names.begin(), field.names.end());
        if (std::meta::is_enum_type(field.arg_type))
            validate_enum(field.arg_type);
        if (field.kind == argument::Kind::Selector) {
            if (optional_prefix)
                reject("clap: selector requires a required single positional prefix", field.member);
            validate_selector(field, options);
        } else if (field.kind == argument::Kind::Remainder && !positional_prefix) {
            if (std::ranges::any_of(fields,
                                    [](const auto &f) { return f.kind == argument::Kind::Named; }))
                reject("clap: named fields are unreachable after immediate remainder",
                       field.member);
            // Built-ins may be unreachable too; unlike user fields this is allowed.
        }
        if (field.kind != argument::Kind::Named) {
            positional_prefix = true;
            optional_prefix = optional_prefix ||
                              field.requirement == argument::Requirement::Optional ||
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
    const auto fields = collect_schema_fields(type, options);
    auto names = validate_schema_fields(fields, options);
    validate_schema_names(type, options, root, names);
}

template <typename Args, settings Options>
inline constexpr bool valid_schema = [] consteval {
    validate_schema(^^Args, Options);
    return true;
}();

// Reset counters and raw tails after aggregate initialization, including active command storage.
template <typename Args, settings Options>
void reset_fields(Args &args) {
    template for (constexpr auto member :
                  std::define_static_array(std::meta::nonstatic_data_members_of(
                      ^^Args, std::meta::access_context::unchecked()))) {
        if constexpr (argument(member, Options).is_count_annotated) {
            args.[:member:] = 0;
        } else if constexpr (argument(member, Options).kind == argument::Kind::Remainder) {
            args.[:member:].clear();
        } else if constexpr (argument(member, Options).kind == argument::Kind::Selector) {
            std::visit(
                [](auto &child) {
                    using Child = std::remove_cvref_t<decltype(child)>;
                    if constexpr (!std::same_as<Child, std::monostate>)
                        reset_fields<Child, Options>(child);
                },
                args.[:member:]);
        }
    }
}

// Validate the schema, initialize arguments and reset counters/raw tails without reading tokens.
template <typename Args, settings Options>
parse_result<Args> parse_stub() {
    static_assert(valid_schema<Args, Options>);
    Args args{};
    reset_fields<Args, Options>(args);
    return parse_result<Args>{std::in_place, std::in_place_index<0>, std::move(args)};
}

} // namespace detail

// Initialization/schema-validation stub only: tokens, requiredness and terminal
// requests are intentionally not processed yet. See README.md for design status.
template <typename Args, settings Settings = settings{}>
parse_result<Args> parse(int, const char *const *) {
    return detail::parse_stub<Args, Settings>();
}

// Span entry point for the initialization-only stub; supplied tokens are not processed.
template <typename Args, settings Settings = settings{}>
parse_result<Args> parse(std::span<const std::string_view>) {
    return detail::parse_stub<Args, Settings>();
}

} // namespace clap

#endif
