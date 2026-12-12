#ifndef CLAP_DETAIL_ANNOTATIONS_H
#define CLAP_DETAIL_ANNOTATIONS_H

#include <clap/annotations.h>
#include <clap/detail/argument.h>
#include <clap/detail/utils.h>

#include <cstddef>
#include <meta>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace clap::detail {

struct annotation_entry {
    annotation value;
    std::size_t ordinal;
};

// Recognize clap annotations and normalize bare name factories; ignore foreign annotations.
consteval std::optional<annotation> read_annotation(std::meta::info reflected) {
    const auto type = std::meta::remove_cvref(std::meta::type_of(reflected));
    if (type == ^^annotation)
        return std::meta::extract<annotation>(reflected);
    if (type == ^^no_delim_t)
        return delimiter(no_delim);
    if (type == std::meta::remove_cvref(^^decltype(short_arg)))
        return annotation{.kind = annotation_kind::short_name, .inferred = true};
    if (type == std::meta::remove_cvref(^^decltype(long_arg)))
        return annotation{.kind = annotation_kind::long_name, .inferred = true};
    if (type == std::meta::remove_cvref(^^decltype(command_name)))
        return annotation{.kind = annotation_kind::command_name, .inferred = true};
    if (type == std::meta::remove_cvref(^^decltype(enum_name)))
        return annotation{.kind = annotation_kind::enum_name, .inferred = true};
    if (type == std::meta::remove_cvref(^^decltype(description)) ||
        type == std::meta::remove_cvref(^^decltype(value_name)) ||
        type == std::meta::remove_cvref(^^decltype(on_repeat)) ||
        type == std::meta::remove_cvref(^^decltype(negative_names)) ||
        type == std::meta::remove_cvref(^^decltype(delimiter)) ||
        type == std::meta::remove_cvref(^^decltype(min_items)))
        return annotation{.kind = annotation_kind::size};
    return std::nullopt;
}

consteval std::vector<annotation_entry> read_annotations(std::meta::info declaration) {
    std::vector<annotation_entry> result;
    std::size_t ordinal = 0;
    for (auto reflected : std::meta::annotations_of(declaration)) {
        if (auto value = read_annotation(reflected))
            result.push_back({.value = *value, .ordinal = ordinal});
        ++ordinal;
    }
    return result;
}

struct named_description {
    static_range<static_text> names;
    static_text description;
};

// Obtain a declaration's identifier, using the primary template name for specializations.
consteval std::string_view declaration_identifier(std::meta::info declaration) {
    if (std::meta::has_identifier(declaration))
        return std::meta::identifier_of(declaration);
    if (std::meta::has_template_arguments(declaration))
        return std::meta::identifier_of(std::meta::template_of(declaration));
    return {};
}

// Preserve alias order and replace inference unless explicitly requested.
consteval named_description describe_names(std::meta::info declaration, annotation_kind kind,
                                           std::span<const annotation_entry> entries) {
    std::vector<static_text> names;
    static_text description;
    for (const auto &entry : entries) {
        const auto &value = entry.value;
        if (value.kind == annotation_kind::description)
            description = value.text;
        else if (value.kind == kind)
            names.push_back(value.inferred ? static_text{to_kebab_case(declaration_identifier(declaration))}
                                           : value.text);
    }
    if (names.empty())
        names.emplace_back(to_kebab_case(declaration_identifier(declaration)));
    return {.names = static_range<static_text>{names}, .description = description};
}

struct enum_record {
    // GCC 16 needs the owner key to distinguish promoted same-named local enumerators.
    std::meta::info owner;
    std::meta::info value;
    named_description metadata;
};

consteval auto describe_enum(std::meta::info type) {
    std::vector<enum_record> result;
    for (auto value : std::meta::enumerators_of(type))
        result.push_back({.owner = type,
                          .value = value,
                          .metadata = describe_names(value, annotation_kind::enum_name, read_annotations(value))});
    return static_range<enum_record>{result};
}

template <std::meta::info Type>
inline constexpr auto enum_description = describe_enum(Type);

consteval auto enum_choices(std::meta::info type) {
    return std::meta::extract<static_range<enum_record>>(
        std::meta::substitute(^^enum_description, {
                                                      std::meta::reflect_constant(type)}));
}

} // namespace clap::detail

#endif
