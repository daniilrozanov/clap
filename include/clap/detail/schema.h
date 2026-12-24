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
#include <cstddef>
#include <cstdint>
#include <meta>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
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
    value,
    constant,
    set_true,
    set_false,
    increment,
    help
};

// Identify a contiguous slice of the command's flat binding array.
struct binding_range {
    std::size_t first;
    std::size_t count;
    // One past the last value-taking spelling within this range, or zero if none.
    std::size_t value_end;
};

// Constants refer to an annotation on the member or an enumerator of its value type.
struct binding_record {
    bool is_short;
    static_text name;
    binding_action action;
    bool from_enumerator = false;
    std::size_t source_ordinal = 0;
};

consteval receiver_info receiver_of(std::meta::info type) {
    return std::meta::extract<receiver_info>(std::meta::substitute(^^receiver, {
                                                                                   type}));
}

consteval std::meta::info binding_constant(std::meta::info member, const binding_record &binding) {
    if (binding.action == binding_action::set_true)
        return std::meta::reflect_constant(true);
    if (binding.action == binding_action::set_false)
        return std::meta::reflect_constant(false);
    if (binding.from_enumerator)
        return std::meta::enumerators_of(receiver_of(std::meta::type_of(member)).element)[binding.source_ordinal];
    return std::meta::extract<annotation>(std::meta::annotations_of(member)[binding.source_ordinal]).constant;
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
    // A vector's delimiter also prevents matching tokens from reaching its positional suffix.
    char choice_delimiter = '\0';
    bool split_before_separator_only = false;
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
class schema_builder;

// Link a selector's variant alternative to its immutable child schema.
struct command_record {
    std::size_t alternative;
    // Non-owning, non-null pointer to a schema promoted to static storage.
    const schema *child;
};

template <typename T>
inline constexpr bool argument_type_valid = requires { T{}; } && std::is_move_constructible_v<T>;

// Hold the statically promoted metadata and lookup tables for one command.
class schema {
public:
    consteval explicit schema(std::meta::info type, settings options = {});

    constexpr std::span<const static_text> names() const { return metadata.names.view(); }
    constexpr static_text description() const { return metadata.description; }
    constexpr std::optional<std::string_view> help_heading() const {
        return heading.data ? std::optional{heading.view()} : std::nullopt;
    }
    constexpr std::span<const field_record> fields() const { return field_table.view(); }
    constexpr auto indices() const { return std::views::indices(fields().size()); }
    constexpr std::span<const binding_record> bindings(const field_record &field) const {
        return binding_table.view().subspan(field.bindings.first, field.bindings.count);
    }
    constexpr std::span<const command_record> commands() const { return children.view(); }
    constexpr bool help_command() const { return has_help_command; }
    constexpr std::span<const binding_record> help_bindings() const { return binding_table.view().subspan(help_begin); }
    constexpr std::size_t position(std::size_t index) const { return positions.view()[index]; }
    constexpr std::size_t suffix_size() const { return suffix_count; }

    // Public const storage keeps schemas structural for static promotion of child commands.
    // Construction is the only writer; consumers receive spans of const records.
    const named_description metadata;
    const static_text heading;
    const static_range<field_record> field_table;
    const static_range<std::size_t> positions;
    const std::size_t suffix_count;
    const static_range<binding_record> binding_table;
    const static_range<command_record> children;
    const bool has_help_command;
    const bool split_after_separator;
    const std::size_t help_begin;
    const schema *const parent = nullptr;
    const static_text path = names().front();

private:
    friend class schema_builder;
    consteval schema(const schema_builder &source, named_description metadata, static_text heading);

    consteval schema(const schema &source, const schema *parent, static_text path,
                     static_range<command_record> children)
        : metadata(source.metadata), heading(source.heading), field_table(source.field_table),
          positions(source.positions), suffix_count(source.suffix_count), binding_table(source.binding_table),
          children(children), has_help_command(source.has_help_command),
          split_after_separator(source.split_after_separator), help_begin(source.help_begin), parent(parent),
          path(path) {}

    consteval schema with_parent(const schema *owner) const {
        const auto canonical =
            owner ? static_text{std::string(owner->path.view()) + " " + std::string(names().front().view())} : path;
        const schema node{*this, owner, canonical, children};
        if (commands().empty())
            return node;
        // Promote the parent's complete metadata before linking its children, avoiding cyclic static objects.
        const auto *parent = std::define_static_object(node);
        std::vector<command_record> linked;
        for (auto command : commands()) {
            command.child = std::define_static_object(command.child->with_parent(parent));
            linked.push_back(command);
        }
        return schema{*this, owner, canonical, static_range<command_record>{linked}};
    }
};

class schema_builder {
    friend class schema;

    consteval explicit schema_builder(const settings &options) : options(options) {}

    // Collect field annotations temporarily before resolving their effective CLI meaning.
    struct field_annotations {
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

        consteval field_kind role(std::meta::info member) const {
            if ((selector && remainder) || ((selector || remainder) && count))
                reject("clap: incompatible field roles", member);
            if (!names.empty() && (selector || remainder))
                reject("clap: names are not applicable to selector or remainder", member);
            if (selector)
                return field_kind::selector;
            if (remainder)
                return field_kind::remainder;
            if (names.empty())
                return field_kind::positional;
            return count ? field_kind::counter : field_kind::named;
        }

        consteval static_text label(std::string_view identifier) const {
            if (value_name)
                return *value_name;
            auto text = to_kebab_case(identifier);
            for (char &c : text)
                c = c == '-' ? '_' : is_lower(c) ? c - 'a' + 'A' : c;
            return static_text{text};
        }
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

    static consteval void validate_command_type(std::meta::info type) {
        if (!std::meta::is_class_type(type) || std::meta::is_union_type(type) || !std::meta::is_aggregate_type(type) ||
            !std::meta::bases_of(type, std::meta::access_context::unchecked()).empty())
            reject("clap: command must be an aggregate without bases or unions", type);
        if (!std::meta::extract<bool>(std::meta::substitute(^^argument_type_valid, {
                                                                                       type})))
            reject("clap: command requires value initialization and move construction", type);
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
                                           std::span<const annotation_entry> entries) {
        for (const auto &entry : entries)
            if (entry.value.kind != annotation_kind::flatten && entry.value.kind != annotation_kind::help_heading)
                reject("clap: flatten only permits help_heading alongside it", member);
        validate_command_type(type);
        const auto annotations = read_annotations(type);
        if (!annotations.empty())
            validate_named(type, annotation_kind::command_name, annotations,
                           describe_names(type, annotation_kind::command_name, annotations), false);
    }

    static consteval field_annotations read_field(std::meta::info member, std::span<const annotation_entry> entries) {
        field_annotations result;
        for (const auto &entry : entries) {
            const auto &value = entry.value;
            switch (value.kind) {
            case annotation_kind::short_name:
            case annotation_kind::long_name:
            case annotation_kind::enum_flags:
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
                validate_delimiter(value.text, member);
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
        if (result.on_repeat)
            validate_repetition(*result.on_repeat, member);
        return result;
    }

    static consteval void validate_repetition(repeat_policy repetition, std::meta::info where) {
        if (repetition != repeat_policy::last_wins && repetition != repeat_policy::error)
            reject("clap: invalid repetition policy", where);
    }

    static consteval void validate_delimiter(static_text delimiter, std::meta::info where) {
        if (delimiter.size > 1)
            reject("clap: delimiter must be empty or one byte", where);
    }

    // Group reflected member facts used during field construction and validation.
    struct field_spec {
        std::meta::info member;
        std::meta::info type;
        field_annotations declaration;
        receiver_info receiver = receiver_of(type);
        bool initialized = std::meta::has_default_member_initializer(member);
        field_kind kind = declaration.role(member);
        bool flag = kind == field_kind::named && receiver.element == ^^bool;
        repeat_policy on_repeat;
        bool negative_names;
        static_text delimiter;
        bool is_enum = std::meta::is_enum_type(receiver.element);
        static_range<named_description> choices;

        consteval field_spec(std::meta::info member, std::meta::info type, std::span<const annotation_entry> entries,
                             const settings &options)
            : member(member), type(type), declaration(read_field(member, entries)) {
            validate_receiver();
            resolve_policies(options);
            if (is_enum) {
                choices = enum_choices(receiver.element);
                validate_enum(receiver.element, choices.view());
            }
            validate_actions();
        }

        consteval void resolve_policies(const settings &options) {
            const bool single_option = kind == field_kind::named && receiver.shape != receiver_shape::collection;
            const bool ordinary_vector = receiver.shape == receiver_shape::collection && kind != field_kind::remainder;
            if (declaration.on_repeat && !single_option)
                reject("clap: repetition override is not applicable", member);
            if (declaration.negative_names && !flag)
                reject("clap: negative names override requires a Boolean flag", member);
            if (declaration.delimiter && !ordinary_vector)
                reject("clap: delimiter requires an ordinary vector", member);
            if (declaration.min_items &&
                (kind != field_kind::positional || receiver.shape != receiver_shape::collection))
                reject("clap: min_items requires an ordinary positional vector", member);
            on_repeat = single_option ? declaration.on_repeat.value_or(options.on_repeat) : repeat_policy::last_wins;
            negative_names = flag && declaration.negative_names.value_or(options.negative_names);
            delimiter = ordinary_vector ? declaration.delimiter.value_or(options.delimiter.value) : static_text{};
        }

        consteval binding_action action(const annotation &name) const {
            if (name.kind == annotation_kind::enum_flags || name.constant != std::meta::info{})
                return binding_action::constant;
            if (flag)
                return binding_action::set_true;
            return kind == field_kind::counter ? binding_action::increment : binding_action::value;
        }

        consteval binding_record binding(const annotation_entry &entry) const {
            const auto &value = entry.value;
            const bool short_name = value.kind == annotation_kind::short_name;
            static_text name;
            if (short_name) {
                const auto letter = value.inferred ? std::meta::identifier_of(member).front() : value.letter;
                if (value.inferred && !is_letter(letter) && !is_digit(letter))
                    reject("clap: invalid short name", member);
                name = static_text{std::string(1, letter)};
            } else {
                name = value.inferred ? static_text{to_kebab_case(std::meta::identifier_of(member))} : value.text;
            }
            const auto operation = action(value);
            return {.is_short = short_name,
                    .name = name,
                    .action = operation,
                    .source_ordinal = operation == binding_action::constant ? entry.ordinal : 0};
        }

        consteval void validate_receiver() const {
            if (kind == field_kind::selector) {
                if (receiver.shape != receiver_shape::variant || initialized)
                    reject("clap: selector requires a variant without an initializer", member);
            } else if (!std::meta::extract<bool>(std::meta::substitute(^^receiver_supported, {
                                                                                                 type}))) {
                reject("clap: unsupported value receiver", member);
            }
            if (kind == field_kind::remainder && receiver.shape != receiver_shape::collection)
                reject("clap: remainder requires vector", member);
            if (flag && receiver.shape == receiver_shape::collection)
                reject("clap: named vector<bool> is not supported", member);
            if (declaration.count &&
                (kind != field_kind::counter || receiver.shape != receiver_shape::scalar || !receiver.countable))
                reject("clap: invalid counter", member);
        }

        consteval void validate_actions() const {
            if (declaration.value_name && !declaration.names.empty() &&
                std::ranges::none_of(declaration.names, [this](const auto &name) consteval {
                    return action(name.value) == binding_action::value;
                }))
                reject("clap: value_name requires input consumption", member);
            for (const auto &entry : declaration.names) {
                if (action(entry.value) != binding_action::constant)
                    continue;
                if (receiver.shape == receiver_shape::collection)
                    reject("clap: constants cannot target collections", member);
                if (entry.value.kind == annotation_kind::enum_flags) {
                    if (choices.count == 0)
                        reject("clap: enum_flags requires a nonempty enum", member);
                    continue;
                }
                const auto constant = entry.value.constant;
                const auto stored = std::meta::type_of(constant);
                if (stored == ^^char *)
                    reject("clap: mutable character pointer constant", member);
                auto source = stored;
                if (stored == ^^const text_constant<std::string_view>)
                    source = ^^std::string_view;
                else if (stored == ^^const text_constant<std::string>)
                    source = ^^std::string;
                else if (!std::meta::is_value(constant))
                    source = std::meta::add_lvalue_reference(stored);
                if (!std::meta::is_convertible_type(source, receiver.element))
                    reject("clap: incompatible constant", member);
                if (std::meta::is_array_type(stored) &&
                    std::meta::extract<const char *>(constant)[std::meta::extent(stored) - 1] != '\0')
                    reject("clap: character array constant requires a final null terminator", member);
            }
        }

        consteval bool required_scalar() const {
            return receiver.shape == receiver_shape::scalar && !initialized && kind != field_kind::counter && !flag;
        }

        consteval field_record record(const std::vector<std::size_t> &path, static_text heading, binding_range bindings,
                                      bool required) const {
            const auto identifier = std::meta::identifier_of(member);
            return {.path = static_range<std::size_t>{path},
                    .identifier = static_text{identifier},
                    .is_enum = is_enum,
                    .shape = receiver.shape,
                    .kind = kind,
                    .required = required,
                    .on_repeat = on_repeat,
                    .delimiter = delimiter,
                    .min_items = declaration.min_items.value_or(0),
                    .description = declaration.description,
                    .heading = heading,
                    .value_name = declaration.label(identifier),
                    .bindings = bindings,
                    .choices = choices};
        }
    };

    // A bool parameter excludes explicit conversions. Runtime-only conversions fail substitution.
    template <auto Constant>
    using assigns_true = std::enable_if_t<[](bool value) { return value; }(Constant)>;

    consteval binding_range append_bindings(const field_spec &field) {
        const auto first = bindings.size();
        std::size_t value_end = 0;
        for (const auto &entry : field.declaration.names) {
            if (entry.value.kind != annotation_kind::enum_flags) {
                bindings.push_back(field.binding(entry));
                if (bindings.back().action == binding_action::value)
                    value_end = bindings.size() - first;
                continue;
            }
            const auto choices = field.choices.view();
            for (const auto i : std::views::indices(choices.size()))
                bindings.push_back({.is_short = false,
                                    .name = choices[i].names.view().front(),
                                    .action = binding_action::constant,
                                    .from_enumerator = true,
                                    .source_ordinal = i});
        }

        if (field.negative_names) {
            for (const auto i : std::views::indices(bindings.size()) | std::views::drop(first))
                if (!bindings[i].is_short &&
                    std::meta::can_substitute(^^assigns_true, {
                                                                  binding_constant(field.member, bindings[i])}))
                    bindings.push_back({.is_short = false,
                                        .name = static_text{"no-" + std::string(bindings[i].name.view())},
                                        .action = binding_action::set_false});
        }
        return {.first = first, .count = bindings.size() - first, .value_end = value_end};
    }

    consteval bool append_selector(const field_spec &field) {
        const auto alternatives = std::meta::template_arguments_of(field.type);
        bool required = true;
        for (const auto i : std::views::indices(alternatives.size())) {
            const auto child = std::meta::dealias(alternatives[i]);
            if (child == ^^std::monostate) {
                if (i != 0)
                    reject("clap: monostate must occur once as the first alternative", field.member);
                required = false;
                continue;
            }
            commands.push_back({.alternative = i, .child = std::define_static_object(schema_builder{options}(child))});
        }
        return required;
    }

    consteval void append_field(const field_spec &field, static_text heading) {
        const auto range = append_bindings(field);
        const bool required = field.kind == field_kind::selector ? append_selector(field) : field.required_scalar();
        fields.push_back(field.record(path, heading, range, required));
    }

    consteval void make_layout(std::meta::info type) {
        positions.reserve(fields.size());
        std::size_t position = 0;
        const field_record *tail = nullptr;
        bool optional = false;
        for (auto &field : fields) {
            positions.push_back(position);
            if (field.is_enum) {
                const auto delimiter = tail && !field.named() ? tail->delimiter.view() : field.delimiter.view();
                if (!delimiter.empty()) {
                    field.choice_delimiter = delimiter.front();
                    field.split_before_separator_only = !field.named() && !options.split_after_separator;
                }
            }
            if (field.named())
                continue;
            const auto reject_field = [&](std::string_view message) consteval {
                reject(message, field_member(type, field.path.view()));
            };
            if (tail) {
                if (tail->kind != field_kind::positional || field.kind != field_kind::positional || !field.required)
                    reject_field("clap: positional argument after a tail or selector");
                ++suffix_size;
            }
            if (optional && field.required)
                reject_field("clap: required positional argument after optional");
            if (field.kind == field_kind::selector && optional)
                reject_field("clap: selector requires a required single positional prefix");
            if (field.kind == field_kind::remainder && position == 0 && !bindings.empty())
                reject_field("clap: named fields are unreachable after immediate remainder");
            if (field.multiple() || field.kind == field_kind::selector)
                tail = &field;
            else if (!field.required)
                optional = true;
            ++position;
        }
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

    consteval bool help_command() const { return options.help && !commands.empty(); }

    consteval void validate_command_names(std::meta::info where) const {
        std::vector<static_text> names;
        if (help_command())
            names.push_back(static_text{"help"});
        for (const auto &command : commands)
            register_aliases(names, command.child->names(), "clap: duplicate command alias", where);
    }

    consteval void append_help() {
        const auto names = options.help_names;
        if (options.help && !names.size)
            reject("clap: enabled built-in requires names", ^^settings);
        help_begin = bindings.size();
        for (const auto i : std::views::indices(names.size)) {
            const auto &name = names.data[i];
            bindings.push_back({.is_short = name.is_short,
                                .name = name.is_short ? static_text{std::string(1, name.short_name)} : name.long_name,
                                .action = binding_action::help});
        }
        if (!options.help) {
            validate_bindings(std::span{bindings}.subspan(help_begin), ^^settings);
            bindings.resize(help_begin);
        }
    }

    static consteval static_text resolve_heading(std::span<const annotation_entry> entries,
                                                 static_text inherited = {}) {
        for (const auto &entry : entries)
            if (entry.value.kind == annotation_kind::help_heading)
                return entry.value.text;
        return inherited;
    }

    consteval void append_members(std::meta::info type, static_text inherited = {}) {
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
                validate_flatten(member, member_type, entries);
                append_members(member_type, heading);
            } else {
                append_field(field_spec{member, member_type, entries, options}, heading);
            }
            path.pop_back();
        }
    }

    consteval schema operator()(std::meta::info type) {
        type = std::meta::dealias(type);
        validate_command_type(type);
        validate_repetition(options.on_repeat, type);
        validate_delimiter(options.delimiter.value, type);
        const auto annotations = read_annotations(type);
        const auto metadata = describe_names(type, annotation_kind::command_name, annotations);
        validate_named(type, annotation_kind::command_name, annotations, metadata);
        append_members(type);
        // An immediate remainder may make help unreachable, so check layout before adding the help option.
        make_layout(type);
        validate_command_names(type);
        append_help();
        validate_bindings(bindings, type);
        return schema{*this, metadata, resolve_heading(annotations)};
    }

private:
    const settings &options;
    std::vector<field_record> fields;
    std::vector<binding_record> bindings;
    std::vector<command_record> commands;
    std::vector<std::size_t> path;
    std::vector<std::size_t> positions;
    std::size_t suffix_size = 0;
    std::size_t help_begin;
};

consteval schema::schema(const schema_builder &source, named_description metadata, static_text heading)
    : metadata(metadata), heading(heading), field_table(source.fields), positions(source.positions),
      suffix_count(source.suffix_size), binding_table(source.bindings), children(source.commands),
      has_help_command(source.help_command()), split_after_separator(source.options.split_after_separator),
      help_begin(source.help_begin) {}

consteval schema::schema(std::meta::info type, settings options)
    : schema(schema_builder{options}(type).with_parent(nullptr)) {}

template <typename Args, settings Options>
inline constexpr schema command_schema{^^Args, Options};

} // namespace clap::detail

#endif
