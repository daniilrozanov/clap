#ifndef _CLAP_HPP_
#define _CLAP_HPP_

/*
 * Requirements.
 *
 * Supported argument types:
 *  - string
 *  - number
 *  - boolean (flags, y/n, etc)
 *  - enum
 *  - custom type initialization
 *
 * Output customization, including colors
 *
 * Help generation with customization support
 *
 * Positional arguments
 *
 * Subcommands (via std::variant?)
 *
 * Map multiple args to one property (--enable-X, --disable-X) and give error if
 * both. May be specifyed both globally (per structure or parser) and per argument
 *
 * Unicode support (?). Should short_arg arg support unicode glyphs?
 *
 * --name bob | --name=bob | -n bob | -n=bob | -nbob
 *
 * Multiple values: --arg 1 --arg 2 --arg 3 => args = [1, 2, 3]
 *
 * Static validation (Args struct correctness) and dynamic validation
 *
 */

/* Questions
 *
 * Actually more preferred is aliasing named arguments but just
 * `short_arg_invert`. So multiple `short_arg` may be better. Or combined
 *
 */

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <iostream>
#include <meta>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace clap {

using namespace std::meta;
using namespace std::ranges;
using namespace std::views;

// (?) Set position of the positional argument so its place in the command line
// doesn't depend on where the corresponding member have met in struct decl.
// Should it be just integer if ever?
struct position { /*int pos*/
};

// clang-format off
template <typename T>
concept text_character = std::same_as<std::remove_cvref_t<T>, char>     ||
                         std::same_as<std::remove_cvref_t<T>, wchar_t>  ||
                         std::same_as<std::remove_cvref_t<T>, char8_t>  ||
                         std::same_as<std::remove_cvref_t<T>, char16_t> ||
                         std::same_as<std::remove_cvref_t<T>, char32_t>;
// clang-format on

// TODO: Revisit support for integer-like user-defined types.
template <typename T>
concept countable_type = std::integral<T>;

template <typename T>
struct short_arg_t : std::false_type {};

template <>
struct short_arg_t<char> {
    const char name;
};

template <>
struct short_arg_t<void> {
    constexpr auto operator()(char c) const { return short_arg_t<char>{c}; }
};

inline constexpr auto short_arg = short_arg_t<void>{};

template <typename T>
struct long_arg_t : std::false_type {};

template <>
struct long_arg_t<char> {
    const char *name;
};

template <>
struct long_arg_t<void> {
    template <std::size_t N>
    consteval auto operator()(const char (&n)[N]) const {
        // Reflection constants cannot contain pointers to string literals.
        return long_arg_t<char>{std::define_static_string(std::string_view{n, N - 1})};
    }
};

inline constexpr auto long_arg = long_arg_t<void>{};

// clang-format off
inline constexpr struct { } count;
// clang-format on

template <text_character T, size_t N>
struct help {
    T str[N];
};

struct value_name {};

struct subcommand {};

namespace detail {

/*
 * Argument's kinds:
 * - Named (by short_arg or long_arg annotation)
 * - Positional
 *
 * Named argument's semantic:
 * - Value (default except for bool)
 * - Count (by `count` annotation)
 * - Flag (default and only for bool)
 *
 * Optional parameters:
 * - std::optional
 * - has value or default initialization
 * - named flag
 * - count (always starts at zero, ignoring the member initializer)
 * - multiple parameters (by definition, doesn't really matter)
 *
 * Multiple parameters:
 * - Positional
 * - Named value
 *
 * Named argument behaviour on multiple occurences:
 * - Error (default, may be global)
 * - Override previous (may be global)
 *
 * Named Multiple argument behaviour on multiple occurences:
 * - Append (default, and probably the only one)
 *
 */

template <typename T>
inline constexpr bool is_count_type =
    countable_type<T> && !std::same_as<std::remove_cv_t<T>, bool> && !text_character<T> &&
    !std::same_as<std::remove_cv_t<T>, signed char> &&
    !std::same_as<std::remove_cv_t<T>, unsigned char>;

constexpr static bool is_upper(char c) { return c >= 'A' && c <= 'Z'; }

constexpr static bool is_lower(char c) { return c >= 'a' && c <= 'z'; }

constexpr static bool is_digit(char c) { return c >= '0' && c <= '9'; }

constexpr static char to_lower(char c) { return is_upper(c) ? (c - 'A' + 'a') : c; }

constexpr static bool is_boundary(char prev, char curr, char next) {
    return (is_lower(prev) && is_upper(curr)) || (is_digit(prev) && is_upper(curr)) ||
           (is_upper(prev) && is_upper(curr) && is_lower(next));
}

constexpr static std::string to_kebab_case(std::string_view input) {
    namespace rv = std::views;

    if (input.empty())
        return {};

    auto padded = rv::concat(rv::single(0), input, rv::single(0));

    auto triples = padded | rv::adjacent<3>;

    auto chunks = triples | rv::transform([](auto t) {
                      auto [prev, curr, next] = t;

                      std::string out;

                      if (curr == 0)
                          return out;

                      if (curr == '_') {
                          out.push_back('-');
                          return out;
                      }

                      if (prev != '\0' && is_boundary(prev, curr, next)) {
                          out.push_back('-');
                      }

                      out.push_back(to_lower(curr));
                      return out;
                  });

    std::string result = chunks | rv::join | std::ranges::to<std::string>();

    std::string cleaned;

    for (char c : result) {
        if (c == '-') {
            if (cleaned.empty())
                continue;
            else if (cleaned.back() == '-')
                continue;
        }
        cleaned.push_back(c);
    }
    if (not cleaned.empty() && cleaned.back() == '-')
        cleaned.pop_back();

    return cleaned;
}

struct argument {
    enum class Kind {
        Named,
        Positional,
    } kind;
    enum class NamedSemantic {
        Value,
        Count,
        Flag,
        None
    } named_semantic;
    enum class Requirement {
        Required,
        Optional
    } requirement;
    enum class Appearance {
        Single,
        Multiple
    } appearance;
    bool is_count_annotated;
    std::optional<char> shortname;
    std::optional<std::string> longname;
    info arg_type;
    info member;

    consteval argument(info m) : member(m) {
        auto annotations = annotations_of(m);

        // Count
        is_count_annotated = any_of(annotations, [](info annotation) {
            return remove_cvref(type_of(annotation)) == remove_cvref(type_of(^^count));
        });

        // Kind
        auto short_annot_it = find_if(annotations, is_short_annotation);
        auto long_annot_it = find_if(annotations, is_long_annotation);
        if (short_annot_it == annotations.end() and long_annot_it == annotations.end())
            kind = Kind::Positional;
        else {
            kind = Kind::Named;
            if (short_annot_it != annotations.end()) {
                if (template_arguments_of(type_of(*short_annot_it))[0] == ^^void)
                    shortname = identifier_of(m)[0];
                else
                    shortname = extract<short_arg_t<char>>(*short_annot_it).name;
            }
            if (long_annot_it != annotations.end()) {
                if (template_arguments_of(type_of(*long_annot_it))[0] == ^^void)
                    longname = to_kebab_case(identifier_of(m));
                else
                    longname = extract<long_arg_t<char>>(*long_annot_it).name;
            }
        }

        // Appearance
        if (is_container(m)) {
            appearance = Appearance::Multiple;
            auto cnt_mems = members_of(type_of(m), access_context::current());
            auto value_type = *find_if(
                cnt_mems, [](info cnt_mem) { return identifier_of(cnt_mem) == "value_type"; });
            arg_type = dealias(value_type);
        } else {
            appearance = Appearance::Single;
            arg_type = type_of(m);
        }

        // Named argument's semantic
        if (kind == Kind::Named) {
            if (arg_type == ^^bool)
                named_semantic = NamedSemantic::Flag;
            else if (is_count_annotated) {
                named_semantic = NamedSemantic::Count;
            } else
                named_semantic = NamedSemantic::Value;
        } else
            named_semantic = NamedSemantic::None;

        // Requirement
        if (is_template_of(m, ^^std::optional) or named_semantic == NamedSemantic::Flag or
            named_semantic == NamedSemantic::Count or has_default_member_initializer(m) or
            is_container(m))
            requirement = Requirement::Optional;
        else
            requirement = Requirement::Required;

        validate();
    }

private:
    consteval void validate() {
        validate_multiagr_requirements();
        validate_positional();
        validate_named();
    }

    consteval void validate_multiagr_requirements() {
        if (appearance == Appearance::Multiple) {
            if (kind != Kind::Positional and
                not(kind == Kind::Named and named_semantic == NamedSemantic::Value))
                throw exception(
                    "Only positional and non-flag non-count named arguments can be a multiarg",
                    ^^argument);
        }
    }

    consteval void validate_positional() {
        if (kind == Kind::Positional) {
            if (is_count_annotated)
                throw exception("Count annotation is not allowed for positional argument",
                                ^^argument);
        }
    }

    consteval void validate_named() {
        if (kind == Kind::Named) {
            if (named_semantic == NamedSemantic::Flag and is_count_annotated)
                throw exception("Count annotation is not allowed for boolean named argument",
                                ^^argument);
            if (is_count_annotated) {
                auto types = std::vector{arg_type};
                auto count_type = substitute(^^is_count_type, types);
                if (not extract<bool>(count_type))
                    throw exception("Count requires a non-boolean non-character integral type",
                                    ^^argument);
            }
        }
    }

    consteval static bool is_template_of(info value, info templ) {
        auto type = type_of(value);
        bool ret = has_template_arguments(type) && template_of(type) == templ;
        return ret;
    }

    consteval static bool is_short_annotation(info annot) {
        return remove_cvref(type_of(annot)) == ^^short_arg_t<void> or
               remove_cvref(type_of(annot)) == ^^short_arg_t<char>;
    }

    consteval static bool is_long_annotation(info annot) {
        return remove_cvref(type_of(annot)) == ^^long_arg_t<void> or
               remove_cvref(type_of(annot)) == ^^long_arg_t<char>;
    }

    consteval static bool is_container(info value) { return is_template_of(value, ^^std::vector); }

    // TODO:
    // - Throw error on agrument construction where possible
    // - Put more info to exception message
    // - Validate manual longname and shortname.
    // - Define optional<bool> flag semantics and negative flag names.
    // - Make clap exception type
    // - create args container class inherited from vector?
};

consteval void validate_positional_multiargs(const std::vector<argument> &arguments) {
    auto positional_args =
        arguments | filter([](auto arg) { return arg.kind == argument::Kind::Positional; });

    // Check if single arguments appear before multiple arguments
    auto is_opts_last = is_partitioned(
        positional_args, [](auto arg) { return arg.appearance == argument::Appearance::Single; });
    if (not is_opts_last)
        throw exception("Multiple positional argument must appear after single ones",
                        ^^validate_positional_multiargs);

    // Check if there is one multiarg at most
    if (count_if(positional_args,
                 [](auto arg) { return arg.appearance == argument::Appearance::Multiple; }) > 1)
        throw exception("Multiple positional argument must appear once at most",
                        ^^validate_positional_multiargs);
}

consteval void validate_optional_positional_args(const std::vector<argument> &arguments) {
    auto positional_args =
        arguments | filter([](auto arg) { return arg.kind == argument::Kind::Positional; });
    auto is_opts_last = is_partitioned(positional_args, [](auto arg) {
        return arg.requirement == argument::Requirement::Required;
    });
    if (not is_opts_last)
        throw exception("Optional positional argument must appear after required ones",
                        ^^validate_optional_positional_args);
}

consteval void validate_short_names(const std::vector<argument> &members) {
    auto short_args = members | filter([](auto &arg) { return arg.shortname.has_value(); }) |
                      to<std::vector<argument>>();
    sort(short_args, {}, &argument::shortname);

    auto is_alnum = [](std::optional<char> c) {
        return is_upper(*c) or is_lower(*c) or is_digit(*c);
    };

    if (auto it = find_if_not(short_args, is_alnum, &argument::shortname); it != short_args.end()) {
        throw exception("Shortname symbol is not allowed", ^^validate_short_names);
    }

    if (auto it = adjacent_find(short_args, {}, &argument::shortname); it != short_args.end()) {
        throw exception("Duplicate short symbols", ^^validate_short_names);
    }
}

consteval void validate_long_names(const std::vector<argument> &members) {
    auto long_args = members | filter([](auto &arg) { return arg.longname.has_value(); }) |
                     to<std::vector<argument>>();
    sort(long_args, {}, &argument::longname);

    auto is_allowed = [](std::optional<std::string> str) {
        return all_of(*str, [](char c) { return is_lower(c) or is_digit(c) or c == '-'; });
    };

    if (auto it = find_if_not(long_args, is_allowed, &argument::longname); it != long_args.end()) {
        throw exception("Longname symbol is not allowed", ^^validate_short_names);
    }

    if (auto it = adjacent_find(long_args, {}, &argument::longname); it != long_args.end()) {
        throw exception("Duplicate long symbols", ^^validate_short_names);
    }
}

//
// consteval void validate_arguments(const std::vector<argument> &arguments) {
//     validate_positional_multiargs(arguments);
//     validate_optional_positional_args(arguments);
// }
//
// consteval std::vector<argument> get_arguments(info type) {
//     auto members = nonstatic_data_members_of(type, access_context::current());
//     auto arguments = members | to<std::vector<argument>>();
//     validate_arguments(arguments);
//     return arguments;
// }

} // namespace detail

struct parse_fn {
    template <typename T>
    T operator()(int argc, char **argv) {
        T args;

        return args;
    }
};

inline constexpr parse_fn parse;

} // namespace clap

#endif
