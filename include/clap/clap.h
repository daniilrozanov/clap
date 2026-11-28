#ifndef CLAP_CLAP_H
#define CLAP_CLAP_H

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <initializer_list>
#include <limits>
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

enum class repeat_policy {
    last_wins,
    error
};

struct help_request {
    std::string_view text;
};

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

struct parse_error {
    parse_errc code;
    std::string message;
    std::optional<std::size_t> argument_index;
};

template <typename Args>
using parse_result = std::expected<std::variant<Args, help_request, version_request>, parse_error>;

template <typename T>
concept text_character =
    std::same_as<std::remove_cvref_t<T>, char> || std::same_as<std::remove_cvref_t<T>, wchar_t> ||
    std::same_as<std::remove_cvref_t<T>, char8_t> ||
    std::same_as<std::remove_cvref_t<T>, char16_t> ||
    std::same_as<std::remove_cvref_t<T>, char32_t>;

template <typename T>
concept countable_type = std::integral<T>;

namespace detail {

// Public members are necessary for structural NTTPs. Never borrow a literal or
// an initializer-list temporary in a reflected annotation or settings object.
struct static_text {
    const char *data = nullptr;
    std::size_t size = 0;

    constexpr static_text() = default;
    consteval static_text(std::string_view value)
        : data(std::define_static_string(value)), size(value.size()) {}

    constexpr std::string_view view() const { return data ? std::string_view{data, size} : ""; }
};

enum class annotation_kind {
    short_name,
    long_name,
    command_name,
    enum_name,
    count,
    subcommand,
    remainder,
    description,
    value_name,
    on_repeat,
    negative_names,
    size,
};

struct annotation {
    annotation_kind kind;
    static_text text{};
    char letter = '\0';
    bool inferred = false;
    std::meta::info constant{};
    repeat_policy repetition = repeat_policy::last_wins;
    bool enabled = false;
};

template <typename T>
consteval std::meta::info reflect_action_constant(const T &value) {
    if constexpr (std::is_array_v<T> && std::same_as<std::remove_extent_t<T>, char>)
        return std::meta::reflect_constant(
            static_text{std::string_view{value, std::extent_v<T> - 1}});
    else if constexpr (std::convertible_to<const T &, std::string_view>)
        return std::meta::reflect_constant(static_text{std::string_view{value}});
    else
        return std::meta::reflect_constant(value);
}

template <annotation_kind Kind>
struct name_factory {
    consteval annotation operator()(char name) const
        requires(Kind == annotation_kind::short_name)
    {
        return {.kind = Kind, .letter = name};
    }

    consteval annotation operator()(std::string_view name) const
        requires(Kind != annotation_kind::short_name)
    {
        return {.kind = Kind, .text = static_text{name}};
    }

    template <std::size_t N>
    consteval annotation operator()(const char (&name)[N]) const
        requires(Kind != annotation_kind::short_name)
    {
        return (*this)(std::string_view{name, N - 1});
    }

    template <typename T>
    consteval annotation operator()(char name, const T &value) const
        requires(Kind == annotation_kind::short_name)
    {
        return {.kind = Kind, .letter = name, .constant = reflect_action_constant(value)};
    }

    template <typename T>
    consteval annotation operator()(std::string_view name, const T &value) const
        requires(Kind == annotation_kind::long_name)
    {
        return {
            .kind = Kind, .text = static_text{name}, .constant = reflect_action_constant(value)};
    }

    template <std::size_t N, typename T>
    consteval annotation operator()(const char (&name)[N], const T &value) const
        requires(Kind == annotation_kind::long_name)
    {
        return (*this)(std::string_view{name, N - 1}, value);
    }
};

template <annotation_kind Kind>
struct text_factory {
    consteval annotation operator()(std::string_view value) const {
        return {.kind = Kind, .text = static_text{value}};
    }
    template <std::size_t N>
    consteval annotation operator()(const char (&value)[N]) const {
        return (*this)(std::string_view{value, N - 1});
    }
};

struct repeat_factory {
    consteval annotation operator()(repeat_policy value) const {
        return {.kind = annotation_kind::on_repeat, .repetition = value};
    }
};

struct negative_factory {
    consteval annotation operator()(bool enabled) const {
        return {.kind = annotation_kind::negative_names, .enabled = enabled};
    }
};

consteval void reject(std::string_view message, std::meta::info where) {
    throw std::meta::exception(message, where);
}

struct builtin_name {
    bool is_short;
    char short_name = '\0';
    static_text long_name{};

    template <annotation_kind Kind>
    consteval builtin_name(name_factory<Kind>) : is_short(Kind == annotation_kind::short_name) {
        reject("clap: built-in names require explicit names without actions", ^^builtin_name);
    }

    consteval builtin_name(annotation value) : is_short(value.kind == annotation_kind::short_name) {
        if ((value.kind != annotation_kind::short_name &&
             value.kind != annotation_kind::long_name) ||
            value.inferred || value.constant != std::meta::info{})
            reject("clap: built-in names require explicit names without actions", ^^builtin_name);
        short_name = value.letter;
        long_name = value.text;
    }
};

struct builtin_names {
    const builtin_name *data;
    std::size_t size;

    consteval builtin_names(std::initializer_list<builtin_name> values)
        : data(std::define_static_array(values).data()), size(values.size()) {}
};

struct version_text {
    bool configured = false;
    static_text value{};

    constexpr version_text() = default;
    consteval version_text(std::string_view text) : configured(true), value(text) {}
    template <std::size_t N>
    consteval version_text(const char (&text)[N]) : version_text(std::string_view{text, N - 1}) {}
};

} // namespace detail

inline constexpr detail::name_factory<detail::annotation_kind::short_name> short_arg{};
inline constexpr detail::name_factory<detail::annotation_kind::long_name> long_arg{};
inline constexpr detail::name_factory<detail::annotation_kind::command_name> command_name{};
inline constexpr detail::name_factory<detail::annotation_kind::enum_name> enum_name{};
inline constexpr detail::annotation count{.kind = detail::annotation_kind::count};
inline constexpr detail::annotation subcommand{.kind = detail::annotation_kind::subcommand};
inline constexpr detail::annotation remainder{.kind = detail::annotation_kind::remainder};
inline constexpr detail::text_factory<detail::annotation_kind::description> description{};
inline constexpr detail::text_factory<detail::annotation_kind::value_name> value_name{};
inline constexpr detail::repeat_factory on_repeat{};
inline constexpr detail::negative_factory negative_names{};

struct settings {
    repeat_policy on_repeat = repeat_policy::last_wins;
    bool negative_names = false;
    bool help = true;
    detail::builtin_names help_names{short_arg('h'), long_arg("help")};
    detail::version_text version{};
    detail::builtin_names version_names{long_arg("version")};
};

namespace detail {

constexpr bool is_upper(char c) { return c >= 'A' && c <= 'Z'; }
constexpr bool is_lower(char c) { return c >= 'a' && c <= 'z'; }
constexpr bool is_digit(char c) { return c >= '0' && c <= '9'; }
constexpr bool is_letter(char c) { return is_upper(c) || is_lower(c); }
constexpr char to_lower(char c) { return is_upper(c) ? c - 'A' + 'a' : c; }

constexpr bool is_boundary(char prev, char curr, char next) {
    return (is_lower(prev) && is_upper(curr)) || (is_digit(prev) && is_upper(curr)) ||
           (is_upper(prev) && is_upper(curr) && is_lower(next));
}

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

consteval std::optional<annotation> read_annotation(std::meta::info value) {
    const auto type = std::meta::remove_cvref(std::meta::type_of(value));
    if (type == ^^annotation)
        return std::meta::extract<annotation>(value);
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
        type == std::meta::remove_cvref(^^decltype(negative_names)))
        reject("clap: annotation factory must be called", value);
    return std::nullopt;
}

consteval std::vector<annotation> read_annotations(std::meta::info declaration) {
    std::vector<annotation> result;
    std::array<unsigned, static_cast<std::size_t>(annotation_kind::size)> counts{};
    for (auto reflected : std::meta::annotations_of(declaration)) {
        if (auto value = read_annotation(reflected)) {
            const auto kind = value->kind;
            const bool repeatable =
                kind == annotation_kind::short_name || kind == annotation_kind::long_name ||
                kind == annotation_kind::command_name || kind == annotation_kind::enum_name;
            if (++counts[static_cast<std::size_t>(kind)] > 1 && !repeatable)
                reject("clap: duplicate singleton annotation", declaration);
            result.push_back(*value);
        }
    }
    return result;
}

template <typename T>
inline constexpr bool is_count_type =
    countable_type<T> && !std::same_as<T, bool> && !text_character<T> &&
    !std::same_as<T, signed char> && !std::same_as<T, unsigned char>;

template <typename T>
inline constexpr bool scalar_type =
    std::same_as<T, bool> || std::same_as<T, char> || std::same_as<T, signed char> ||
    std::same_as<T, unsigned char> || std::same_as<T, short> || std::same_as<T, unsigned short> ||
    std::same_as<T, int> || std::same_as<T, unsigned> || std::same_as<T, long> ||
    std::same_as<T, unsigned long> || std::same_as<T, long long> ||
    std::same_as<T, unsigned long long> || std::same_as<T, float> || std::same_as<T, double> ||
    std::same_as<T, long double> || std::same_as<T, std::string> || std::is_enum_v<T>;

enum class receiver_shape {
    scalar,
    optional,
    collection,
    variant
};

template <typename T>
struct receiver_traits {
    using element = T;
    static constexpr receiver_shape shape = receiver_shape::scalar;
};
template <typename T>
struct receiver_traits<std::optional<T>> {
    using element = T;
    static constexpr receiver_shape shape = receiver_shape::optional;
};
template <typename T, typename Allocator>
struct receiver_traits<std::vector<T, Allocator>> {
    using element = T;
    static constexpr receiver_shape shape = receiver_shape::collection;
};
template <typename... T>
struct receiver_traits<std::variant<T...>> {
    using element = void;
    static constexpr receiver_shape shape = receiver_shape::variant;
};

struct receiver_info {
    receiver_shape shape;
    std::meta::info element;
    bool supported;
    bool countable;
};

template <typename T>
inline constexpr receiver_info receiver = {
    receiver_traits<T>::shape,
    ^^typename receiver_traits<T>::element,
    scalar_type<typename receiver_traits<T>::element>,
    is_count_type<T>,
};

consteval long double power_of_two(int exponent) {
    long double result = 1;
    while (exponent--)
        result *= 2;
    return result;
}

template <typename Integer, std::floating_point Float>
consteval bool float_fits_integer(Float value) {
    const long double limit = power_of_two(std::numeric_limits<Integer>::digits);
    const long double number = static_cast<long double>(value);
    const long double lower = std::is_signed_v<Integer> ? -limit : 0;
    return number >= lower && number < limit;
}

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
        return static_cast<std::uintmax_t>(value) <=
               static_cast<std::uintmax_t>(std::numeric_limits<Target>::max());
    } else if constexpr (std::integral<Target>) {
        return float_fits_integer<Target>(value) &&
               static_cast<Source>(static_cast<Target>(value)) == value;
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

    consteval explicit argument(std::meta::info m, settings options = {}) : member(m) {
        if (!std::meta::is_nonstatic_data_member(m) || !std::meta::is_public(m) ||
            std::meta::is_bit_field(m) || !std::meta::has_identifier(m))
            reject("clap: unsupported instance member", m);
        const auto type = std::meta::dealias(std::meta::type_of(m));
        if (std::meta::is_const_type(type) || std::meta::is_volatile_type(type) ||
            std::meta::is_reference_type(type) || std::meta::is_array_type(type))
            reject("clap: unsupported member type", m);
        const auto classification =
            std::meta::extract<receiver_info>(std::meta::substitute(^^receiver, std::array{
                                                                                    type}));
        shape = classification.shape;
        arg_type = std::meta::dealias(classification.element);
        has_initializer = std::meta::has_default_member_initializer(m);
        appearance =
            shape == receiver_shape::collection ? Appearance::Multiple : Appearance::Single;
        on_repeat = options.on_repeat;
        negative_names = options.negative_names;
        const auto annotations = read_annotations(m);
        bool selector = false, raw = false, repeat_override = false, negative_override = false;
        bool explicit_label = false;
        for (const auto &a : annotations) {
            switch (a.kind) {
            case annotation_kind::short_name:
            case annotation_kind::long_name:
                break;
            case annotation_kind::count:
                is_count_annotated = true;
                break;
            case annotation_kind::subcommand:
                selector = true;
                break;
            case annotation_kind::remainder:
                raw = true;
                break;
            case annotation_kind::description:
                description = a.text.view();
                break;
            case annotation_kind::value_name:
                value_name = a.text.view();
                explicit_label = true;
                break;
            case annotation_kind::on_repeat:
                on_repeat = a.repetition;
                repeat_override = true;
                break;
            case annotation_kind::negative_names:
                negative_names = a.enabled;
                negative_override = true;
                break;
            default:
                reject("clap: annotation is not applicable to a field", m);
            }
        }
        if (on_repeat != repeat_policy::last_wins && on_repeat != repeat_policy::error)
            reject("clap: invalid repetition policy", m);
        if ((selector && raw) || ((selector || raw) && is_count_annotated))
            reject("clap: incompatible field roles", m);
        kind = selector ? Kind::Selector : raw ? Kind::Remainder : Kind::Positional;
        const bool boolean = arg_type == ^^bool;
        for (const auto &a : annotations) {
            if (a.kind != annotation_kind::short_name && a.kind != annotation_kind::long_name)
                continue;
            if (selector || raw)
                reject("clap: names are not applicable to selector or remainder", m);
            kind = Kind::Named;
            const bool short_name = a.kind == annotation_kind::short_name;
            std::string name;
            if (a.inferred)
                name = short_name ? std::string(1, std::meta::identifier_of(m).front())
                                  : to_kebab_case(std::meta::identifier_of(m));
            else
                name = short_name ? std::string(1, a.letter) : std::string(a.text.view());
            const bool constant = a.constant != std::meta::info{};
            const auto action = constant || boolean  ? Action::Constant
                                : is_count_annotated ? Action::Increment
                                                     : Action::Value;
            names.push_back({short_name, std::move(name), action,
                             constant  ? a.constant
                             : boolean ? std::meta::reflect_constant(true)
                                       : std::meta::info{}});
        }
        if (selector) {
            if (shape != receiver_shape::variant || has_initializer)
                reject("clap: selector requires a variant without an initializer", m);
        } else if (!classification.supported) {
            reject("clap: unsupported value receiver", m);
        }
        if (raw &&
            (shape != receiver_shape::collection || arg_type != std::meta::dealias(^^std::string)))
            reject("clap: remainder requires vector<string>", m);
        if (kind == Kind::Named && boolean && shape == receiver_shape::collection)
            reject("clap: named vector<bool> is not supported", m);
        if (is_count_annotated &&
            (kind != Kind::Named || shape != receiver_shape::scalar || !classification.countable))
            reject("clap: invalid counter", m);
        if (repeat_override &&
            (kind != Kind::Named || is_count_annotated || shape == receiver_shape::collection))
            reject("clap: repetition override is not applicable", m);
        if (negative_override && (kind != Kind::Named || !boolean))
            reject("clap: negative names override requires a Boolean flag", m);
        for (const auto &name : names) {
            if (name.action != Action::Constant)
                continue;
            if (shape == receiver_shape::collection)
                reject("clap: constants cannot target collections", m);
            if (!std::meta::extract<bool>(
                    std::meta::substitute(^^constant_compatible, std::array{
                                                                     arg_type, name.constant})))
                reject("clap: incompatible constant", m);
        }
        if (kind == Kind::Named && boolean && negative_names) {
            const auto explicit_count = names.size();
            for (std::size_t i = 0; i < explicit_count; ++i) {
                if (!names[i].is_short && std::meta::extract<bool>(names[i].constant))
                    names.push_back({false, "no-" + names[i].name, Action::Constant,
                                     std::meta::reflect_constant(false), true});
            }
        }
        const bool consumes = kind == Kind::Positional || selector || raw ||
                              std::ranges::any_of(names, [](const auto &name) {
                                  return name.action == Action::Value;
                              });
        if (explicit_label && !consumes)
            reject("clap: value_name requires input consumption", m);
        if (!explicit_label) {
            value_name = to_kebab_case(std::meta::identifier_of(m));
            for (char &c : value_name)
                c = c == '-' ? '_' : is_lower(c) ? c - 'a' + 'A' : c;
        }
        requirement = has_initializer || shape == receiver_shape::optional ||
                              shape == receiver_shape::collection || is_count_annotated ||
                              (kind == Kind::Named && boolean)
                          ? Requirement::Optional
                          : Requirement::Required;
        if (selector) {
            const auto alternatives = std::meta::template_arguments_of(type);
            if (!alternatives.empty() &&
                std::meta::dealias(alternatives.front()) == ^^std::monostate)
                requirement = Requirement::Optional;
        }
    }
};

constexpr bool valid_long_name(std::string_view name) {
    if (name.empty() || !(is_letter(name.front()) || is_digit(name.front())))
        return false;
    for (char c : name)
        if (!is_letter(c) && !is_digit(c) && c != '-' && c != '_' && c != '.')
            return false;
    return true;
}

consteval void validate_name(const argument::binding &name, std::meta::info where) {
    if (name.is_short) {
        if (name.name.size() != 1 || !is_letter(name.name.front()))
            reject("clap: invalid short name", where);
    } else if (!valid_long_name(name.name))
        reject("clap: invalid long name", where);
}

consteval void validate_bindings(const std::vector<argument::binding> &names,
                                 std::meta::info where) {
    for (std::size_t i = 0; i < names.size(); ++i) {
        validate_name(names[i], where);
        for (std::size_t j = 0; j < i; ++j)
            if (names[i].is_short == names[j].is_short && names[i].name == names[j].name)
                reject("clap: duplicate option name", where);
    }
}

consteval void validate_short_names(const std::vector<argument> &fields) {
    std::vector<argument::binding> names;
    for (const auto &field : fields)
        for (const auto &name : field.names)
            if (name.is_short)
                names.push_back(name);
    validate_bindings(names, ^^validate_short_names);
}

consteval void validate_long_names(const std::vector<argument> &fields) {
    std::vector<argument::binding> names;
    for (const auto &field : fields)
        for (const auto &name : field.names)
            if (!name.is_short)
                names.push_back(name);
    validate_bindings(names, ^^validate_long_names);
}

consteval void validate_positional_multiargs(const std::vector<argument> &fields) {
    bool tail = false;
    for (const auto &field : fields) {
        if (field.kind == argument::Kind::Named)
            continue;
        if (tail)
            reject("clap: positional argument after a tail or selector", field.member);
        tail = field.appearance == argument::Appearance::Multiple ||
               field.kind == argument::Kind::Selector;
    }
}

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

struct named_metadata {
    std::vector<std::string> names;
    std::string description;
};

consteval std::string_view declaration_identifier(std::meta::info declaration) {
    if (std::meta::has_identifier(declaration))
        return std::meta::identifier_of(declaration);
    if (std::meta::has_template_arguments(declaration))
        return std::meta::identifier_of(std::meta::template_of(declaration));
    reject("clap: name cannot be inferred; provide an explicit name", declaration);
    return {};
}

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

consteval void validate_builtin_names(builtin_names list, bool enabled,
                                      std::vector<argument::binding> &all) {
    if (enabled && !list.size)
        reject("clap: enabled built-in requires names", ^^settings);
    std::vector<argument::binding> names;
    for (std::size_t i = 0; i < list.size; ++i) {
        const auto &name = list.data[i];
        names.push_back(
            {name.is_short,
             name.is_short ? std::string(1, name.short_name) : std::string(name.long_name.view()),
             argument::Action::None});
    }
    validate_bindings(names, ^^settings);
    if (enabled)
        all.insert(all.end(), names.begin(), names.end());
}

consteval void validate_schema(std::meta::info type, settings options = {}, bool root = true) {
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
            const auto alternatives = std::meta::template_arguments_of(
                std::meta::dealias(std::meta::type_of(field.member)));
            std::vector<std::string> command_names;
            bool monostate = false;
            for (std::size_t i = 0; i < alternatives.size(); ++i) {
                const auto child = std::meta::dealias(alternatives[i]);
                if (child == ^^std::monostate) {
                    if (i != 0 || monostate)
                        reject("clap: monostate must occur once as the first alternative",
                               field.member);
                    monostate = true;
                    continue;
                }
                validate_schema(child, options, false);
                for (const auto &name :
                     read_named_metadata(child, annotation_kind::command_name).names) {
                    if (std::ranges::find(command_names, name) != command_names.end())
                        reject("clap: duplicate command alias", field.member);
                    command_names.push_back(name);
                }
            }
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
    validate_builtin_names(options.help_names, options.help, names);
    validate_builtin_names(options.version_names, root && options.version.configured, names);
    validate_bindings(names, type);
}

template <typename Args, settings Options>
inline constexpr bool valid_schema = [] consteval {
    validate_schema(^^Args, Options);
    return true;
}();

template <typename Args>
inline constexpr auto members = std::define_static_array(
    std::meta::nonstatic_data_members_of(^^Args, std::meta::access_context::unchecked()));

template <typename Args, settings Options, std::size_t... I>
void reset_fields(Args &args, std::index_sequence<I...>) {
    (
        [&] {
            constexpr auto member = members<Args>[I];
            if constexpr (argument(member, Options).is_count_annotated) {
                args.[:member:] = 0;
            } else if constexpr (argument(member, Options).kind == argument::Kind::Remainder) {
                args.[:member:].clear();
            } else if constexpr (argument(member, Options).kind == argument::Kind::Selector) {
                std::visit(
                    [](auto &child) {
                        using Child = std::remove_cvref_t<decltype(child)>;
                        if constexpr (!std::same_as<Child, std::monostate>)
                            reset_fields<Child, Options>(
                                child, std::make_index_sequence<members<Child>.size()>{});
                    },
                    args.[:member:]);
            }
        }(),
        ...);
}

template <typename Args, settings Options>
parse_result<Args> parse_stub() {
    static_assert(valid_schema<Args, Options>);
    Args args{};
    reset_fields<Args, Options>(args, std::make_index_sequence<members<Args>.size()>{});
    return parse_result<Args>{std::in_place, std::in_place_index<0>, std::move(args)};
}

} // namespace detail

// Initialization/schema-validation stub only: tokens, requiredness and terminal
// requests are intentionally not processed yet. See README.md for design status.
template <typename Args, settings Settings = settings{}>
parse_result<Args> parse(int, const char *const *) {
    return detail::parse_stub<Args, Settings>();
}

template <typename Args, settings Settings = settings{}>
parse_result<Args> parse(std::span<const std::string_view>) {
    return detail::parse_stub<Args, Settings>();
}

} // namespace clap

#endif
