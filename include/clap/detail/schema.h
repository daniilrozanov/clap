#ifndef CLAP_DETAIL_SCHEMA_H
#define CLAP_DETAIL_SCHEMA_H

#include <clap/annotations.h>
#include <clap/detail/annotations.h>
#include <clap/detail/argument.h>
#include <clap/detail/conversion.h>
#include <clap/detail/utils.h>
#include <clap/settings.h>

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <meta>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace clap::detail {

enum class field_kind : std::uint8_t {
    named,
    counter,
    positional,
    selector,
    remainder
};

enum class binding_action : std::uint8_t {
    none,
    value,
    constant,
    set_true,
    set_false,
    increment,
    help,
    version
};

// Identify a contiguous slice of the command's flat binding array.
struct binding_range {
    std::size_t first;
    std::size_t count;
};

// Associate one option spelling with its action and source annotation for explicit constants.
struct binding_record {
    bool is_short;
    static_text name;
    binding_action action;
    std::size_t annotation_ordinal = 0;
};

consteval std::meta::info binding_constant(std::meta::info member, const binding_record &binding) {
    if (binding.action == binding_action::set_true)
        return std::meta::reflect_constant(true);
    if (binding.action == binding_action::set_false)
        return std::meta::reflect_constant(false);
    return std::meta::extract<annotation>(std::meta::annotations_of(member)[binding.annotation_ordinal]).constant;
}

// Describe a field's resolved receiver, CLI behavior, bindings, and help metadata.
struct field_record {
    static_range<std::size_t> path;
    static_text identifier;
    bool is_enum;
    receiver_shape shape;
    field_kind kind;
    bool required;
    repeat_policy on_repeat;
    static_text delimiter;
    std::size_t min_items;
    static_text description;
    static_text heading;
    static_text value_name;
    binding_range bindings;
    static_range<named_description> choices;

    constexpr bool named() const { return kind == field_kind::named || kind == field_kind::counter; }
    constexpr bool multiple() const { return shape == receiver_shape::collection; }
    constexpr std::optional<std::string_view> help_heading() const {
        return heading.data ? std::optional{heading.view()} : std::nullopt;
    }
};

consteval std::meta::info field_member(std::meta::info type, std::span<const std::size_t> path) {
    std::meta::info member;
    for (const auto index : path) {
        member = std::meta::nonstatic_data_members_of(type, std::meta::access_context::unchecked())[index];
        type = std::meta::type_of(member);
    }
    return member;
}

template <typename Args, field_record Field>
consteval std::meta::info field_member() {
    return field_member(^^Args, Field.path.view());
}

template <typename Args, field_record Field>
using field_receiver = [:std::meta::type_of(field_member<Args, Field>()):];

template <typename Args, field_record Field>
using field_value = typename receiver_traits<field_receiver<Args, Field>>::element;

template <field_record Field, std::size_t Depth = 0, typename Args>
decltype(auto) field_access(Args &args) noexcept {
    constexpr auto member = std::meta::nonstatic_data_members_of(
        ^^std::remove_cv_t<Args>, std::meta::access_context::unchecked())[Field.path.view()[Depth]];
    if constexpr (Depth + 1 == Field.path.view().size())
        return (args.[:member:]);
    else
        return field_access<Field, Depth + 1>(args.[:member:]);
}

class schema;

// Link a selector's variant alternative to its immutable child schema.
struct command_record {
    std::size_t alternative;
    // Non-owning, non-null pointer to a schema promoted to static storage.
    const schema *child;
};

// Hold the statically promoted metadata and lookup tables for one command.
struct schema_storage {
    named_description metadata;
    static_text heading;
    static_range<field_record> fields;
    static_range<std::size_t> positions;
    std::size_t suffix_size;
    static_range<binding_record> bindings;
    static_range<command_record> commands;
    bool help_command;
    binding_range help;
    binding_range version;
    static_text version_text;
};

template <typename T>
inline constexpr bool argument_type_valid = requires { T{}; } && std::is_move_constructible_v<T>;

class schema {
public:
    consteval explicit schema(std::meta::info type, settings options = {}, bool root = true)
        : storage(build(type, options, root)) {}

    constexpr std::span<const static_text> names() const { return storage.metadata.names.view(); }
    constexpr static_text description() const { return storage.metadata.description; }
    constexpr std::optional<std::string_view> help_heading() const {
        return storage.heading.data ? std::optional{storage.heading.view()} : std::nullopt;
    }
    constexpr std::span<const field_record> fields() const { return storage.fields.view(); }
    constexpr auto indices() const { return std::views::indices(fields().size()); }
    constexpr std::span<const binding_record> bindings(const field_record &field) const {
        return storage.bindings.view().subspan(field.bindings.first, field.bindings.count);
    }
    constexpr std::span<const command_record> commands() const { return storage.commands.view(); }
    constexpr bool help_command() const { return storage.help_command; }
    constexpr std::span<const binding_record> builtin_bindings() const {
        return storage.bindings.view().subspan(storage.help.first);
    }
    constexpr std::span<const binding_record> help_bindings() const {
        return storage.bindings.view().subspan(storage.help.first, storage.help.count);
    }
    constexpr std::span<const binding_record> version_bindings() const {
        return storage.bindings.view().subspan(storage.version.first, storage.version.count);
    }
    constexpr static_text version_text() const { return storage.version_text; }
    constexpr std::size_t position(std::size_t index) const { return storage.positions.view()[index]; }
    constexpr std::size_t suffix_size() const { return storage.suffix_size; }

    // Public const storage keeps schemas structural for static promotion of child commands.
    // Construction is the only writer; consumers receive spans of const records.
    const schema_storage storage;

private:
    // Group reflected member facts used during field construction and validation.
    struct member_info {
        std::meta::info member;
        std::meta::info type;
        receiver_info receiver;
        bool initialized;
    };

    // Collect field annotations temporarily before resolving their effective CLI meaning.
    struct field_declaration {
        std::vector<annotation_entry> names;
        bool count = false;
        bool selector = false;
        bool remainder = false;
        static_text description{};
        std::optional<static_text> value_name;
        std::optional<repeat_policy> on_repeat;
        std::optional<bool> negative_names;
        std::optional<static_text> delimiter;
        std::optional<std::size_t> min_items;
    };

    // Reject known factories used without their required arguments and repeated singleton markers.
    static consteval void validate_annotations(std::meta::info declaration, std::span<const annotation_entry> entries) {
        std::array<unsigned, static_cast<std::size_t>(annotation_kind::size)> counts{};
        for (const auto &entry : entries) {
            const auto kind = entry.value.kind;
            if (kind == annotation_kind::size)
                reject("clap: annotation factory must be called",
                       std::meta::annotations_of(declaration)[entry.ordinal]);
            const bool repeatable = kind == annotation_kind::short_name || kind == annotation_kind::long_name ||
                                    kind == annotation_kind::command_name || kind == annotation_kind::enum_name;
            if (++counts[static_cast<std::size_t>(kind)] > 1 && !repeatable)
                reject("clap: duplicate singleton annotation", declaration);
        }
    }

    static consteval void validate_named(std::meta::info declaration, annotation_kind kind,
                                         std::span<const annotation_entry> entries, const named_description &metadata,
                                         bool infer_default = true) {
        validate_annotations(declaration, entries);
        bool explicit_name = false;
        bool inferred = false;
        for (const auto &entry : entries) {
            const auto &value = entry.value;
            if (value.kind != annotation_kind::description && value.kind != kind &&
                !(kind == annotation_kind::command_name && value.kind == annotation_kind::help_heading))
                reject("clap: annotation is not applicable to this declaration", declaration);
            if (value.kind == kind) {
                explicit_name = true;
                inferred = inferred || value.inferred;
            }
        }
        if (!explicit_name && !infer_default)
            return;
        if ((!explicit_name || inferred) && declaration_identifier(declaration).empty())
            reject("clap: name cannot be inferred; provide an explicit name", declaration);
        const auto names = metadata.names.view();
        for (const auto i : std::views::indices(names.size())) {
            if (kind == annotation_kind::command_name && !valid_long_name(names[i].view()))
                reject("clap: invalid command name", declaration);
            if (has_alias(names.first(i), names[i].view()))
                reject("clap: duplicate text alias", declaration);
        }
    }

    static consteval void register_aliases(std::vector<static_text> &seen, std::span<const static_text> names,
                                           std::string_view duplicate, std::meta::info where) {
        for (const auto &name : names)
            if (has_alias(seen, name.view()))
                reject(duplicate, where);
        seen.append_range(names);
    }

    static consteval void validate_enum(std::meta::info type, std::span<const named_description> choices) {
        const auto entries = read_annotations(type);
        validate_annotations(type, entries);
        if (!entries.empty())
            reject("clap: annotation is not applicable to an enum type", type);
        std::vector<static_text> names;
        const auto enumerators = std::meta::enumerators_of(type);
        for (const auto index : std::views::indices(choices.size())) {
            const auto value = enumerators[index];
            const auto &choice = choices[index];
            validate_named(value, annotation_kind::enum_name, read_annotations(value), choice);
            register_aliases(names, choice.names.view(), "clap: duplicate enum alias", value);
        }
    }

    static consteval void validate_command_type(std::meta::info type, settings options) {
        if (!std::meta::is_class_type(type) || std::meta::is_union_type(type) || !std::meta::is_aggregate_type(type) ||
            !std::meta::bases_of(type, std::meta::access_context::unchecked()).empty())
            reject("clap: command must be an aggregate without bases or unions", type);
        if (!std::meta::extract<bool>(std::meta::substitute(^^argument_type_valid, {
                                                                                       type})))
            reject("clap: command requires value initialization and move construction", type);
        if (options.on_repeat != repeat_policy::last_wins && options.on_repeat != repeat_policy::error)
            reject("clap: invalid repetition policy", type);
    }

    static consteval void validate_non_argument(std::meta::info member, std::span<const annotation_entry> entries) {
        for (const auto &entry : entries) {
            const auto kind = entry.value.kind;
            const bool command_metadata =
                std::meta::is_type(member) && std::meta::is_class_type(member) &&
                (kind == annotation_kind::description || kind == annotation_kind::help_heading ||
                 kind == annotation_kind::command_name);
            if (!command_metadata)
                reject("clap: annotation is not applicable to a non-argument member", member);
        }
    }

    static consteval std::meta::info validate_member(std::meta::info member) {
        if (!std::meta::is_public(member) || std::meta::is_bit_field(member) || !std::meta::has_identifier(member))
            reject("clap: unsupported instance member", member);
        const auto type = std::meta::dealias(std::meta::type_of(member));
        if (std::meta::is_const_type(type) || std::meta::is_volatile_type(type) || std::meta::is_reference_type(type) ||
            std::meta::is_array_type(type))
            reject("clap: unsupported member type", member);
        return type;
    }

    static consteval void validate_flatten(std::meta::info member, std::meta::info type,
                                           std::span<const annotation_entry> entries, settings options) {
        for (const auto &entry : entries)
            if (entry.value.kind != annotation_kind::flatten && entry.value.kind != annotation_kind::help_heading)
                reject("clap: flatten only permits help_heading alongside it", member);
        validate_command_type(type, options);
        const auto annotations = read_annotations(type);
        if (!annotations.empty())
            validate_named(type, annotation_kind::command_name, annotations,
                           describe_names(type, annotation_kind::command_name, annotations), false);
    }

    static consteval field_declaration read_field(std::meta::info member, std::span<const annotation_entry> entries) {
        field_declaration result;
        for (const auto &entry : entries) {
            const auto &value = entry.value;
            switch (value.kind) {
            case annotation_kind::short_name:
            case annotation_kind::long_name:
                result.names.push_back(entry);
                break;
            case annotation_kind::count:
                result.count = true;
                break;
            case annotation_kind::subcommand:
                result.selector = true;
                break;
            case annotation_kind::remainder:
                result.remainder = true;
                break;
            case annotation_kind::description:
                result.description = value.text;
                break;
            case annotation_kind::help_heading:
                break;
            case annotation_kind::value_name:
                result.value_name = value.text;
                break;
            case annotation_kind::on_repeat:
                result.on_repeat = value.repetition;
                break;
            case annotation_kind::negative_names:
                result.negative_names = value.enabled;
                break;
            case annotation_kind::delimiter:
                result.delimiter = value.text;
                break;
            case annotation_kind::min_items:
                if (!value.enabled)
                    reject("clap: min_items requires a nonnegative size", member);
                result.min_items = value.minimum;
                break;
            default:
                reject("clap: annotation is not applicable to a field", member);
            }
        }
        return result;
    }

    static consteval binding_record make_binding(const annotation_entry &entry, const member_info &info, bool counter) {
        const auto &value = entry.value;
        const bool short_name = value.kind == annotation_kind::short_name;
        std::string name;
        if (value.inferred)
            name = short_name ? std::string(1, std::meta::identifier_of(info.member).front())
                              : to_kebab_case(std::meta::identifier_of(info.member));
        else
            name = short_name ? std::string(1, value.letter) : std::string(value.text.view());
        const bool constant = value.constant != std::meta::info{};
        const bool boolean = info.receiver.element == ^^bool;
        return {.is_short = short_name,
                .name = static_text{name},
                .action = constant  ? binding_action::constant
                          : boolean ? binding_action::set_true
                          : counter ? binding_action::increment
                                    : binding_action::value,
                .annotation_ordinal = constant ? entry.ordinal : 0};
    }

    static consteval void validate_field(const member_info &info, const field_declaration &declaration, field_kind kind,
                                         repeat_policy repetition, std::span<const binding_record> bindings) {
        const auto member = info.member;
        const auto &receiver = info.receiver;
        const bool boolean = receiver.element == ^^bool;
        if (repetition != repeat_policy::last_wins && repetition != repeat_policy::error)
            reject("clap: invalid repetition policy", member);
        if ((declaration.selector && declaration.remainder) ||
            ((declaration.selector || declaration.remainder) && declaration.count))
            reject("clap: incompatible field roles", member);
        if (!declaration.names.empty() && (declaration.selector || declaration.remainder))
            reject("clap: names are not applicable to selector or remainder", member);
        for (const auto &entry : declaration.names) {
            const auto &name = entry.value;
            if (name.kind == annotation_kind::short_name && name.inferred) {
                const auto initial = std::meta::identifier_of(member).front();
                if (!is_letter(initial) && !is_digit(initial))
                    reject("clap: invalid short name", member);
            }
        }
        if (declaration.selector) {
            if (receiver.shape != receiver_shape::variant || info.initialized)
                reject("clap: selector requires a variant without an initializer", member);
        } else if (!std::meta::extract<bool>(std::meta::substitute(^^receiver_supported, {
                                                                                             info.type}))) {
            reject("clap: unsupported value receiver", member);
        }
        if (declaration.remainder && receiver.shape != receiver_shape::collection)
            reject("clap: remainder requires vector", member);
        if (kind == field_kind::named && boolean && receiver.shape == receiver_shape::collection)
            reject("clap: named vector<bool> is not supported", member);
        if (declaration.count &&
            (kind != field_kind::counter || receiver.shape != receiver_shape::scalar || !receiver.countable))
            reject("clap: invalid counter", member);
        if (declaration.on_repeat && (kind != field_kind::named || receiver.shape == receiver_shape::collection))
            reject("clap: repetition override is not applicable", member);
        if (declaration.negative_names && (kind != field_kind::named || !boolean))
            reject("clap: negative names override requires a Boolean flag", member);
        if (declaration.delimiter && (receiver.shape != receiver_shape::collection || declaration.remainder))
            reject("clap: delimiter requires an ordinary vector", member);
        if (declaration.min_items && (kind != field_kind::positional || receiver.shape != receiver_shape::collection))
            reject("clap: min_items requires an ordinary positional vector", member);
        const bool consumes =
            kind == field_kind::positional || kind == field_kind::selector || kind == field_kind::remainder ||
            std::ranges::any_of(bindings, [](const auto &binding) { return binding.action == binding_action::value; });
        if (declaration.value_name && !consumes)
            reject("clap: value_name requires input consumption", member);
        for (const auto &binding : bindings) {
            if (binding.action != binding_action::constant)
                continue;
            if (receiver.shape == receiver_shape::collection)
                reject("clap: constants cannot target collections", member);
            // Constants must be implicitly convertible to the value type, as in copy-initialization.
            if (!std::meta::extract<bool>(std::meta::substitute(
                    ^^std::convertible_to,
                    {
                        std::meta::type_of(binding_constant(member, binding)), receiver.element})))
                reject("clap: incompatible constant", member);
        }
    }

    static consteval binding_range validate_and_bind(const member_info &info, const field_declaration &declaration,
                                                     field_kind kind, repeat_policy repetition, bool negative_names,
                                                     std::vector<binding_record> &bindings) {
        const auto first = bindings.size();
        for (const auto &entry : declaration.names)
            bindings.push_back(make_binding(entry, info, declaration.count));
        validate_field(info, declaration, kind, repetition, std::span<const binding_record>{bindings}.subspan(first));

        // Generate inverse names only for positive explicit long Boolean aliases.
        if (negative_names) {
            for (const auto i : std::views::indices(bindings.size()) | std::views::drop(first))
                if (!bindings[i].is_short &&
                    binding_constant(info.member, bindings[i]) == std::meta::reflect_constant(true))
                    bindings.push_back({.is_short = false,
                                        .name = static_text{"no-" + std::string(bindings[i].name.view())},
                                        .action = binding_action::set_false});
        }
        return {.first = first, .count = bindings.size() - first};
    }

    static consteval bool append_selector(const member_info &info, settings options,
                                          std::vector<command_record> &commands) {
        const auto alternatives = std::meta::template_arguments_of(info.type);
        bool required = true;
        for (const auto i : std::views::indices(alternatives.size())) {
            const auto child = std::meta::dealias(alternatives[i]);
            if (child == ^^std::monostate) {
                if (i != 0)
                    reject("clap: monostate must occur once as the first alternative", info.member);
                required = false;
                continue;
            }
            commands.push_back({.alternative = i, .child = std::define_static_object(schema{child, options, false})});
        }
        return required;
    }

    static consteval field_record append_field(std::meta::info member, std::meta::info type,
                                               const std::vector<std::size_t> &path, settings options,
                                               std::span<const annotation_entry> entries, static_text heading,
                                               std::vector<binding_record> &bindings,
                                               std::vector<command_record> &commands) {
        member_info info{
            .member = member,
            .type = type,
            .receiver = std::meta::extract<receiver_info>(std::meta::substitute(^^detail::receiver,
                                                                                {
                                                                                    type})),
            .initialized = std::meta::has_default_member_initializer(member),
        };
        info.receiver.element = std::meta::dealias(info.receiver.element);
        const auto &receiver = info.receiver;
        const auto declaration = read_field(member, entries);
        const auto kind = declaration.selector        ? field_kind::selector
                          : declaration.remainder     ? field_kind::remainder
                          : declaration.names.empty() ? field_kind::positional
                          : declaration.count         ? field_kind::counter
                                                      : field_kind::named;
        const bool flag = kind == field_kind::named && receiver.element == ^^bool;
        const auto repetition = declaration.on_repeat.value_or(options.on_repeat);
        const bool negative_names = flag && declaration.negative_names.value_or(options.negative_names);
        const auto field_bindings = validate_and_bind(info, declaration, kind, repetition, negative_names, bindings);

        const bool required =
            kind == field_kind::selector
                ? append_selector(info, options, commands)
                : receiver.shape == receiver_shape::scalar && !info.initialized && kind != field_kind::counter && !flag;

        static_text label;
        if (declaration.value_name) {
            label = *declaration.value_name;
        } else {
            auto text = to_kebab_case(std::meta::identifier_of(member));
            for (char &c : text)
                c = c == '-' ? '_' : is_lower(c) ? c - 'a' + 'A' : c;
            label = static_text{text};
        }
        static_range<named_description> choices;
        if (std::meta::is_enum_type(receiver.element)) {
            choices = enum_choices(receiver.element);
            validate_enum(receiver.element, choices.view());
        }
        return {.path = static_range<std::size_t>{path},
                .identifier = static_text{std::meta::identifier_of(member)},
                .is_enum = std::meta::is_enum_type(receiver.element),
                .shape = receiver.shape,
                .kind = kind,
                .required = required,
                .on_repeat = kind == field_kind::named && receiver.shape != receiver_shape::collection
                                 ? repetition
                                 : repeat_policy::last_wins,
                .delimiter = receiver.shape == receiver_shape::collection && kind != field_kind::remainder
                                 ? declaration.delimiter.value_or(options.delimiter.value)
                                 : static_text{},
                .min_items = declaration.min_items.value_or(0),
                .description = declaration.description,
                .heading = heading,
                .value_name = label,
                .bindings = field_bindings,
                .choices = choices};
    }

    static consteval auto make_layout(std::meta::info type, std::span<const field_record> fields, bool has_named) {
        std::vector<std::size_t> positions;
        positions.reserve(fields.size());
        std::size_t position = 0;
        std::optional<field_kind> tail;
        std::size_t suffix_size = 0;
        bool optional = false;
        for (const auto &field : fields) {
            positions.push_back(position);
            if (field.named())
                continue;
            const auto reject_field = [&](std::string_view message) consteval {
                reject(message, field_member(type, field.path.view()));
            };
            if (tail) {
                if (*tail != field_kind::positional || field.kind != field_kind::positional || !field.required)
                    reject_field("clap: positional argument after a tail or selector");
                ++suffix_size;
            }
            if (optional && field.required)
                reject_field("clap: required positional argument after optional");
            if (field.kind == field_kind::selector && optional)
                reject_field("clap: selector requires a required single positional prefix");
            if (field.kind == field_kind::remainder && position == 0 && has_named)
                reject_field("clap: named fields are unreachable after immediate remainder");
            if (field.multiple() || field.kind == field_kind::selector)
                tail = field.kind;
            else if (!field.required)
                optional = true;
            ++position;
        }
        return std::pair{static_range<std::size_t>{positions}, suffix_size};
    }

    static consteval void validate_bindings(std::span<const binding_record> bindings, std::meta::info where) {
        for (const auto i : std::views::indices(bindings.size())) {
            const auto &binding = bindings[i];
            const auto name = binding.name.view();
            if (binding.is_short) {
                if (name.size() != 1 || name.front() < '!' || name.front() > '~' || name.front() == '-')
                    reject("clap: invalid short name", where);
            } else if (!valid_long_name(name)) {
                reject("clap: invalid long name", where);
            }
            for (const auto j : std::views::indices(i))
                if (binding.is_short == bindings[j].is_short && name == bindings[j].name.view())
                    reject("clap: duplicate option name", where);
        }
    }

    static consteval void validate_command_names(std::span<const command_record> commands, bool help_command,
                                                 std::meta::info where) {
        std::vector<static_text> names;
        if (help_command)
            names.push_back(static_text{"help"});
        for (const auto &command : commands)
            register_aliases(names, command.child->names(), "clap: duplicate command alias", where);
    }

    static consteval binding_range append_builtin(builtin_names names, bool enabled, binding_action action,
                                                  std::vector<binding_record> &bindings) {
        if (enabled && !names.size)
            reject("clap: enabled built-in requires names", ^^settings);
        std::vector<binding_record> values;
        for (const auto i : std::views::indices(names.size)) {
            const auto &name = names.data[i];
            values.push_back({.is_short = name.is_short,
                              .name = name.is_short ? static_text{std::string(1, name.short_name)} : name.long_name,
                              .action = action});
        }
        validate_bindings(values, ^^settings);
        const auto first = bindings.size();
        if (enabled)
            bindings.insert(bindings.end(), values.begin(), values.end());
        return {.first = first, .count = bindings.size() - first};
    }

    static consteval static_text resolve_heading(std::span<const annotation_entry> entries,
                                                 static_text inherited = {}) {
        for (const auto &entry : entries)
            if (entry.value.kind == annotation_kind::help_heading)
                return entry.value.text;
        return inherited;
    }

    static consteval void append_members(std::meta::info type, settings options, std::vector<std::size_t> &path,
                                         std::vector<field_record> &fields, std::vector<binding_record> &bindings,
                                         std::vector<command_record> &commands, static_text inherited = {}) {
        std::size_t index = 0;
        for (auto member : std::meta::members_of(type, std::meta::access_context::unchecked())) {
            const auto entries = read_annotations(member);
            validate_annotations(member, entries);
            if (!std::meta::is_nonstatic_data_member(member)) {
                validate_non_argument(member, entries);
                continue;
            }

            const auto member_type = validate_member(member);
            const auto heading = resolve_heading(entries, inherited);
            path.push_back(index++);
            if (std::ranges::any_of(entries,
                                    [](const auto &entry) { return entry.value.kind == annotation_kind::flatten; })) {
                validate_flatten(member, member_type, entries, options);
                append_members(member_type, options, path, fields, bindings, commands, heading);
            } else {
                fields.push_back(
                    append_field(member, member_type, path, options, entries, heading, bindings, commands));
            }
            path.pop_back();
        }
    }

    static consteval schema_storage build(std::meta::info type, settings options, bool root) {
        type = std::meta::dealias(type);
        validate_command_type(type, options);
        const auto annotations = read_annotations(type);
        const auto metadata = describe_names(type, annotation_kind::command_name, annotations);
        validate_named(type, annotation_kind::command_name, annotations, metadata);
        std::vector<field_record> fields;
        std::vector<binding_record> bindings;
        std::vector<command_record> commands;
        std::vector<std::size_t> path;
        append_members(type, options, path, fields, bindings, commands);
        // An immediate remainder may make built-ins unreachable, so check layout before adding them.
        const auto [positions, suffix_size] = make_layout(type, fields, !bindings.empty());
        const bool help_command = options.help && !commands.empty();
        validate_command_names(commands, help_command, type);
        const auto help = append_builtin(options.help_names, options.help, binding_action::help, bindings);
        const auto version = append_builtin(options.version_names, root && options.version.configured,
                                            binding_action::version, bindings);
        validate_bindings(bindings, type);
        return {.metadata = metadata,
                .heading = resolve_heading(annotations),
                .fields = static_range<field_record>{fields},
                .positions = positions,
                .suffix_size = suffix_size,
                .bindings = static_range<binding_record>{bindings},
                .commands = static_range<command_record>{commands},
                .help_command = help_command,
                .help = help,
                .version = version,
                .version_text = root && options.version.configured ? options.version.value : static_text{}};
    }
};

template <typename Args, settings Options>
inline constexpr schema command_schema{^^Args, Options};

} // namespace clap::detail

#endif
