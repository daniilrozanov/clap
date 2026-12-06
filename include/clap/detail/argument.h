#ifndef CLAP_DETAIL_ARGUMENT_H
#define CLAP_DETAIL_ARGUMENT_H

#include <clap/annotations.h>
#include <clap/scan_error.h>
#include <clap/scanner.h>
#include <clap/settings.h>

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <meta>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace clap {

template <typename T>
concept text_character =
    std::same_as<std::remove_cvref_t<T>, char> || std::same_as<std::remove_cvref_t<T>, wchar_t> ||
    std::same_as<std::remove_cvref_t<T>, char8_t> || std::same_as<std::remove_cvref_t<T>, char16_t> ||
    std::same_as<std::remove_cvref_t<T>, char32_t>;

template <typename T>
concept countable_type = std::integral<T>;

namespace detail {

constexpr bool is_upper(char c) { return c >= 'A' && c <= 'Z'; }
constexpr bool is_lower(char c) { return c >= 'a' && c <= 'z'; }
constexpr bool is_digit(char c) { return c >= '0' && c <= '9'; }
constexpr bool is_letter(char c) { return is_upper(c) || is_lower(c); }
constexpr char to_lower(char c) { return is_upper(c) ? c - 'A' + 'a' : c; }

// Detect identifier word boundaries at camel-case, acronym and digit/uppercase transitions.
constexpr bool is_boundary(char prev, char curr, char next) {
    return (is_lower(prev) && is_upper(curr)) || (is_digit(prev) && is_upper(curr)) ||
           (is_upper(prev) && is_upper(curr) && is_lower(next));
}

// Convert identifiers to lowercase kebab-case while collapsing and trimming separators.
constexpr std::string to_kebab_case(std::string_view input) {
    std::string result;
    for (std::size_t i = 0; i < input.size(); ++i) {
        const char c = input[i];
        const char next = i + 1 < input.size() ? input[i + 1] : '\0';
        if (c == '_' || c == '-') {
            if (!result.empty() && result.back() != '-')
                result.push_back('-');
            continue;
        }
        if (i && is_boundary(input[i - 1], c, next) && !result.empty() && result.back() != '-')
            result.push_back('-');
        result.push_back(to_lower(c));
    }
    if (!result.empty() && result.back() == '-')
        result.pop_back();
    return result;
}

// Recognize clap annotations and normalize bare name factories; ignore foreign annotations.
consteval std::optional<annotation> read_annotation(std::meta::info value) {
    using namespace std::meta;
    const auto type = remove_cvref(type_of(value));
    if (type == ^^annotation)
        return extract<annotation>(value);
    if (type == remove_cvref(^^decltype(short_arg)))
        return annotation{.kind = annotation_kind::short_name, .inferred = true};
    if (type == remove_cvref(^^decltype(long_arg)))
        return annotation{.kind = annotation_kind::long_name, .inferred = true};
    if (type == remove_cvref(^^decltype(command_name)))
        return annotation{.kind = annotation_kind::command_name, .inferred = true};
    if (type == remove_cvref(^^decltype(enum_name)))
        return annotation{.kind = annotation_kind::enum_name, .inferred = true};
    return std::nullopt;
}

// Reject known factories used without their required arguments and repeated singleton markers.
consteval void validate_annotations(std::meta::info declaration) {
    std::array<unsigned, static_cast<std::size_t>(annotation_kind::size)> counts{};
    for (auto reflected : std::meta::annotations_of(declaration)) {
        const auto type = std::meta::remove_cvref(std::meta::type_of(reflected));
        if (type == std::meta::remove_cvref(^^decltype(description)) ||
            type == std::meta::remove_cvref(^^decltype(value_name)) ||
            type == std::meta::remove_cvref(^^decltype(on_repeat)) ||
            type == std::meta::remove_cvref(^^decltype(negative_names)))
            reject("clap: annotation factory must be called", reflected);
        if (auto value = read_annotation(reflected)) {
            const auto kind = value->kind;
            const bool repeatable = kind == annotation_kind::short_name || kind == annotation_kind::long_name ||
                                    kind == annotation_kind::command_name || kind == annotation_kind::enum_name;
            if (++counts[static_cast<std::size_t>(kind)] > 1 && !repeatable)
                reject("clap: duplicate singleton annotation", declaration);
        }
    }
}

consteval std::vector<annotation> read_annotations(std::meta::info declaration) {
    std::vector<annotation> result;
    for (auto reflected : std::meta::annotations_of(declaration))
        if (auto value = read_annotation(reflected))
            result.push_back(*value);
    return result;
}

template <typename T>
inline constexpr bool is_count_type = countable_type<T> && !std::same_as<T, bool> && !text_character<T> &&
                                      !std::same_as<T, signed char> && !std::same_as<T, unsigned char>;

template <typename T>
inline constexpr bool scalar_type = requires(std::string_view text) {
    { scanner<T>::scan(text) } -> std::same_as<std::expected<T, scan_error>>;
};

enum class receiver_shape {
    scalar,
    optional,
    collection,
    variant
};

// Treat an unwrapped receiver as a scalar whose element is the receiver type itself.
template <typename T>
struct receiver_traits {
    using element = T;
    static constexpr receiver_shape shape = receiver_shape::scalar;
};
// Classify an optional receiver and expose its contained value type.
template <typename T>
struct receiver_traits<std::optional<T>> {
    using element = T;
    static constexpr receiver_shape shape = receiver_shape::optional;
};
// Classify a vector receiver as a collection and expose its element type.
template <typename T, typename Allocator>
struct receiver_traits<std::vector<T, Allocator>> {
    using element = T;
    static constexpr receiver_shape shape = receiver_shape::collection;
};
// Identify variant storage for command selectors rather than ordinary value receivers.
template <typename... T>
struct receiver_traits<std::variant<T...>> {
    using element = void;
    static constexpr receiver_shape shape = receiver_shape::variant;
};

// Package receiver shape, reflected element type and counter classification.
struct receiver_info {
    receiver_shape shape;
    std::meta::info element;
    bool countable;
};

template <typename T>
inline constexpr receiver_info receiver = {
    receiver_traits<T>::shape,
    ^^typename receiver_traits<T>::element,
    is_count_type<T>,
};

template <typename T>
inline constexpr bool receiver_supported =
    receiver_traits<typename receiver_traits<T>::element>::shape == receiver_shape::scalar &&
    scalar_type<typename receiver_traits<T>::element> &&
    (receiver_traits<T>::shape == receiver_shape::collection
         ? std::is_move_constructible_v<typename receiver_traits<T>::element>
         : std::is_assignable_v<std::add_lvalue_reference_t<T>,
                                std::add_rvalue_reference_t<typename receiver_traits<T>::element>>);

// Compute an exact power-of-two bound for integral range checks.
consteval long double power_of_two(int exponent) {
    long double result = 1;
    while (exponent--)
        result *= 2;
    return result;
}

// Check the half-open integer range before casting, without rounding an integer maximum to Float.
// This checks range only; callers separately verify that no fractional value is lost.
template <typename Integer, std::floating_point Float>
consteval bool float_fits_integer(Float value) {
    const long double limit = power_of_two(std::numeric_limits<Integer>::digits);
    const long double number = static_cast<long double>(value);
    const long double lower = std::is_signed_v<Integer> ? -limit : 0;
    return number >= lower && number < limit;
}

// Require exact typed, enum, text or numeric compatibility for a concrete constant value.
template <typename Target, typename Source>
consteval bool compatible_constant(Source value) {
    if constexpr (std::same_as<Target, Source>)
        return true;
    else if constexpr (std::same_as<Target, std::string>)
        return std::same_as<Source, static_text>;
    else if constexpr (std::same_as<Target, bool> || std::is_enum_v<Target>)
        return false;
    else if constexpr (!std::is_arithmetic_v<Target> || !std::is_arithmetic_v<Source>)
        return false;
    else if constexpr (std::integral<Target> && std::integral<Source>) {
        if constexpr (std::is_signed_v<Source>) {
            if (value < 0) {
                if constexpr (!std::is_signed_v<Target>)
                    return false;
                else
                    return static_cast<std::intmax_t>(value) >=
                           static_cast<std::intmax_t>(std::numeric_limits<Target>::lowest());
            }
        }
        return static_cast<std::uintmax_t>(value) <= static_cast<std::uintmax_t>(std::numeric_limits<Target>::max());
    } else if constexpr (std::integral<Target>) {
        return float_fits_integer<Target>(value) && static_cast<Source>(static_cast<Target>(value)) == value;
    } else {
        const auto wide = static_cast<long double>(value);
        if (!(wide >= static_cast<long double>(std::numeric_limits<Target>::lowest()) &&
              wide <= static_cast<long double>(std::numeric_limits<Target>::max())))
            return false;
        const Target converted = static_cast<Target>(value);
        if constexpr (std::integral<Source>)
            return float_fits_integer<Source>(converted) && static_cast<Source>(converted) == value;
        else
            return static_cast<Source>(converted) == value;
    }
}

template <typename Target, auto Value>
inline constexpr bool constant_compatible = compatible_constant<Target>(Value);

// Describe one reflected field's role, aliases, actions and effective parsing policies.
struct argument {
    enum class Kind {
        Named,
        Positional,
        Selector,
        Remainder
    } kind;
    enum class Action {
        Value,
        Constant,
        Increment,
        None
    };
    enum class Requirement {
        Required,
        Optional
    } requirement;
    enum class Appearance {
        Single,
        Multiple
    } appearance;

    // Associate one option spelling with its action, constant payload and generation status.
    struct binding {
        bool is_short;
        std::string name;
        Action action;
        std::meta::info constant{};
        bool generated = false;
    };

    receiver_shape shape;
    bool is_count_annotated = false;
    bool has_initializer;
    std::vector<binding> names;
    std::meta::info arg_type;
    std::meta::info member;
    std::string description;
    std::string value_name;
    repeat_policy on_repeat;
    bool negative_names;

private:
    // Hold facts about the C++ member independently of its CLI annotations.
    struct member_info {
        std::meta::info type;
        receiver_info receiver;
        bool has_initializer;
    };

    // Preserve declared aliases and distinguish absent overrides from explicit values.
    struct field_declaration {
        std::vector<annotation> names;
        bool count = false;
        bool selector = false;
        bool remainder = false;
        static_text description{};
        std::optional<static_text> value_name;
        std::optional<repeat_policy> on_repeat;
        std::optional<bool> negative_names;
    };

    // Classify the member before interpreting its annotations.
    static consteval member_info inspect_member(std::meta::info m) {
        const auto type = std::meta::dealias(std::meta::type_of(m));
        const auto classification = std::meta::extract<receiver_info>(std::meta::substitute(^^receiver, std::array{
                                                                                                            type}));
        return {type, classification, std::meta::has_default_member_initializer(m)};
    }

    // Collect field annotations without deriving their effective behavior.
    static consteval field_declaration read_field_declaration(std::meta::info m) {
        field_declaration declaration;
        for (const auto &a : read_annotations(m)) {
            switch (a.kind) {
            case annotation_kind::short_name:
            case annotation_kind::long_name:
                declaration.names.push_back(a);
                break;
            case annotation_kind::count:
                declaration.count = true;
                break;
            case annotation_kind::subcommand:
                declaration.selector = true;
                break;
            case annotation_kind::remainder:
                declaration.remainder = true;
                break;
            case annotation_kind::description:
                declaration.description = a.text;
                break;
            case annotation_kind::value_name:
                declaration.value_name = a.text;
                break;
            case annotation_kind::on_repeat:
                declaration.on_repeat = a.repetition;
                break;
            case annotation_kind::negative_names:
                declaration.negative_names = a.enabled;
                break;
            default:
                break;
            }
        }
        return declaration;
    }

    // Resolve role markers and effective field policies before building aliases.
    consteval void resolve_declaration(const field_declaration &declaration, settings options) {
        is_count_annotated = declaration.count;
        description = declaration.description.view();
        on_repeat = declaration.on_repeat.value_or(options.on_repeat);
        negative_names = declaration.negative_names.value_or(options.negative_names);
        kind = declaration.selector         ? Kind::Selector
               : declaration.remainder      ? Kind::Remainder
               : !declaration.names.empty() ? Kind::Named
                                            : Kind::Positional;
    }

    // Derive one explicit alias spelling and its individual action.
    consteval binding make_binding(const annotation &a) const {
        const bool short_name = a.kind == annotation_kind::short_name;
        std::string name;
        if (a.inferred)
            name = short_name ? std::string(1, std::meta::identifier_of(member).front())
                              : to_kebab_case(std::meta::identifier_of(member));
        else
            name = short_name ? std::string(1, a.letter) : std::string(a.text.view());
        const bool constant = a.constant != std::meta::info{};
        const bool boolean = arg_type == ^^bool;
        const auto action = constant || boolean  ? Action::Constant
                            : is_count_annotated ? Action::Increment
                                                 : Action::Value;
        return {short_name, std::move(name), action,
                constant  ? a.constant
                : boolean ? std::meta::reflect_constant(true)
                          : std::meta::info{}};
    }

    // Retain the order of explicit aliases.
    consteval void make_explicit_bindings(const field_declaration &declaration) {
        for (const auto &a : declaration.names) {
            names.push_back(make_binding(a));
        }
    }

    // Check receiver and policy constraints once the field role is known.
    consteval void validate_field(const member_info &info, const field_declaration &declaration) const {
        const bool boolean = arg_type == ^^bool;
        if (on_repeat != repeat_policy::last_wins && on_repeat != repeat_policy::error)
            reject("clap: invalid repetition policy", member);
        if ((declaration.selector && declaration.remainder) ||
            ((declaration.selector || declaration.remainder) && is_count_annotated))
            reject("clap: incompatible field roles", member);
        if (!declaration.names.empty() && (declaration.selector || declaration.remainder))
            reject("clap: names are not applicable to selector or remainder", member);
        if (declaration.selector) {
            if (shape != receiver_shape::variant || has_initializer)
                reject("clap: selector requires a variant without an initializer", member);
        } else if (!std::meta::extract<bool>(std::meta::substitute(^^receiver_supported, std::array{
                                                                                             info.type}))) {
            reject("clap: unsupported value receiver", member);
        }
        if (declaration.remainder &&
            (shape != receiver_shape::collection || arg_type != std::meta::dealias(^^std::string)))
            reject("clap: remainder requires vector<string>", member);
        if (kind == Kind::Named && boolean && shape == receiver_shape::collection)
            reject("clap: named vector<bool> is not supported", member);
        if (is_count_annotated && (kind != Kind::Named || shape != receiver_shape::scalar || !info.receiver.countable))
            reject("clap: invalid counter", member);
        if (declaration.on_repeat && (kind != Kind::Named || is_count_annotated || shape == receiver_shape::collection))
            reject("clap: repetition override is not applicable", member);
        if (declaration.negative_names && (kind != Kind::Named || !boolean))
            reject("clap: negative names override requires a Boolean flag", member);
        const bool consumes = kind == Kind::Positional || kind == Kind::Selector || kind == Kind::Remainder ||
                              std::ranges::any_of(names, [](const auto &name) { return name.action == Action::Value; });
        if (declaration.value_name && !consumes)
            reject("clap: value_name requires input consumption", member);
    }

    consteval void validate_constants() const {
        for (const auto &name : names) {
            if (name.action != Action::Constant)
                continue;
            if (shape == receiver_shape::collection)
                reject("clap: constants cannot target collections", member);
            if (!std::meta::extract<bool>(std::meta::substitute(^^constant_compatible, std::array{
                                                                                           arg_type, name.constant})))
                reject("clap: incompatible constant", member);
        }
    }

    // Generate inverse names only for positive explicit long Boolean aliases.
    consteval void append_negative_bindings() {
        const bool boolean = arg_type == ^^bool;
        if (kind == Kind::Named && boolean && negative_names) {
            const auto explicit_count = names.size();
            for (std::size_t i = 0; i < explicit_count; ++i) {
                if (!names[i].is_short && names[i].constant == std::meta::reflect_constant(true))
                    names.push_back(
                        {false, "no-" + names[i].name, Action::Constant, std::meta::reflect_constant(false), true});
            }
        }
    }

    // Infer the placeholder after all alias actions are known.
    consteval void resolve_value_name(const field_declaration &declaration) {
        if (declaration.value_name) {
            value_name = declaration.value_name->view();
        } else {
            value_name = to_kebab_case(std::meta::identifier_of(member));
            for (char &c : value_name)
                c = c == '-' ? '_' : is_lower(c) ? c - 'a' + 'A' : c;
        }
    }

    // Infer requiredness from storage, field role and selector alternatives.
    consteval void resolve_requirement(const member_info &info) {
        requirement = has_initializer || shape == receiver_shape::optional || shape == receiver_shape::collection ||
                              is_count_annotated || (kind == Kind::Named && arg_type == ^^bool)
                          ? Requirement::Optional
                          : Requirement::Required;
        if (kind == Kind::Selector && shape == receiver_shape::variant) {
            const auto alternatives = std::meta::template_arguments_of(info.type);
            if (!alternatives.empty() && std::meta::dealias(alternatives.front()) == ^^std::monostate)
                requirement = Requirement::Optional;
        }
    }

public:
    static consteval void validate_member(std::meta::info m) {
        if (!std::meta::is_nonstatic_data_member(m) || !std::meta::is_public(m) || std::meta::is_bit_field(m) ||
            !std::meta::has_identifier(m))
            reject("clap: unsupported instance member", m);
        const auto type = std::meta::dealias(std::meta::type_of(m));
        if (std::meta::is_const_type(type) || std::meta::is_volatile_type(type) || std::meta::is_reference_type(type) ||
            std::meta::is_array_type(type))
            reject("clap: unsupported member type", m);
    }

    consteval void validate() const {
        for (const auto &a : read_annotations(member))
            switch (a.kind) {
            case annotation_kind::short_name:
            case annotation_kind::long_name:
            case annotation_kind::count:
            case annotation_kind::subcommand:
            case annotation_kind::remainder:
            case annotation_kind::description:
            case annotation_kind::value_name:
            case annotation_kind::on_repeat:
            case annotation_kind::negative_names:
                break;
            default:
                reject("clap: annotation is not applicable to a field", member);
            }
        const auto info = inspect_member(member);
        const auto declaration = read_field_declaration(member);
        validate_field(info, declaration);
        validate_constants();
    }

    // Infer a field's complete CLI metadata from its declaration.
    consteval explicit argument(std::meta::info m, settings options = {}) : member(m) {
        const auto info = inspect_member(m);
        shape = info.receiver.shape;
        arg_type = std::meta::dealias(info.receiver.element);
        has_initializer = info.has_initializer;
        appearance = shape == receiver_shape::collection ? Appearance::Multiple : Appearance::Single;
        const auto declaration = read_field_declaration(m);
        resolve_declaration(declaration, options);
        make_explicit_bindings(declaration);
        append_negative_bindings();
        resolve_value_name(declaration);
        resolve_requirement(info);
    }
};

// Check the shared ASCII alphabet and leading-character rule for long and command names.
constexpr bool valid_long_name(std::string_view name) {
    if (name.empty() || !(is_letter(name.front()) || is_digit(name.front())))
        return false;
    for (char c : name)
        if (!is_letter(c) && !is_digit(c) && c != '-' && c != '_' && c != '.')
            return false;
    return true;
}

// Reject invalid short or long spellings and attach errors to the source declaration.
consteval void validate_name(const argument::binding &name, std::meta::info where) {
    if (name.is_short) {
        if (name.name.size() != 1 || !is_letter(name.name.front()))
            reject("clap: invalid short name", where);
    } else if (!valid_long_name(name.name))
        reject("clap: invalid long name", where);
}

// Validate option spellings and reject duplicates within the separate short/long namespaces.
consteval void validate_bindings(const std::vector<argument::binding> &names, std::meta::info where) {
    for (std::size_t i = 0; i < names.size(); ++i) {
        validate_name(names[i], where);
        for (std::size_t j = 0; j < i; ++j)
            if (names[i].is_short == names[j].is_short && names[i].name == names[j].name)
                reject("clap: duplicate option name", where);
    }
}

// Check every short alias across the supplied fields, including inferred names.
consteval void validate_short_names(const std::vector<argument> &fields) {
    std::vector<argument::binding> names;
    for (const auto &field : fields)
        for (const auto &name : field.names)
            if (name.is_short)
                names.push_back(name);
    validate_bindings(names, ^^validate_short_names);
}

// Check explicit, inferred and generated long aliases for invalid spellings or collisions.
consteval void validate_long_names(const std::vector<argument> &fields) {
    std::vector<argument::binding> names;
    for (const auto &field : fields)
        for (const auto &name : field.names)
            if (!name.is_short)
                names.push_back(name);
    validate_bindings(names, ^^validate_long_names);
}

// Require positional collections, raw tails and selectors to terminate the positional layout.
consteval void validate_positional_multiargs(const std::vector<argument> &fields) {
    bool tail = false;
    for (const auto &field : fields) {
        if (field.kind == argument::Kind::Named)
            continue;
        if (tail)
            reject("clap: positional argument after a tail or selector", field.member);
        tail = field.appearance == argument::Appearance::Multiple || field.kind == argument::Kind::Selector;
    }
}

// Require optional positional receivers to follow all required positional receivers.
consteval void validate_optional_positional_args(const std::vector<argument> &fields) {
    bool optional = false;
    for (const auto &field : fields) {
        if (field.kind == argument::Kind::Named)
            continue;
        if (optional && field.requirement == argument::Requirement::Required)
            reject("clap: required positional argument after optional", field.member);
        optional = optional || field.requirement == argument::Requirement::Optional;
    }
}

// Validate a built-in name list and add its names to collision checks only when enabled.
consteval void validate_builtin_names(builtin_names list, bool enabled, std::vector<argument::binding> &all) {
    if (enabled && !list.size)
        reject("clap: enabled built-in requires names", ^^settings);
    std::vector<argument::binding> names;
    for (std::size_t i = 0; i < list.size; ++i) {
        const auto &name = list.data[i];
        names.push_back({name.is_short,
                         name.is_short ? std::string(1, name.short_name) : std::string(name.long_name.view()),
                         argument::Action::None});
    }
    validate_bindings(names, ^^settings);
    if (enabled)
        all.insert(all.end(), names.begin(), names.end());
}

} // namespace detail

} // namespace clap

#endif
