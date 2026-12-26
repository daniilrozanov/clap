#ifndef CLAP_ANNOTATIONS_H
#define CLAP_ANNOTATIONS_H

#include <clap/detail/utils.h>

#include <concepts>
#include <cstddef>
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace clap {

/** Tag type for disabling collection delimiter splitting. */
struct no_delim_t {
    explicit constexpr no_delim_t() = default;
};

/**
 * Disable splitting in @ref clap::settings::delimiter or @ref clap::delimiter.
 *
 * As a field annotation, `[[=clap::no_delim]]` is equivalent to
 * `[[=clap::delimiter(clap::no_delim)]]`, with the same applicability and singleton rules.
 */
inline constexpr no_delim_t no_delim{};

/** Select how ordinary named single values and flags handle repeated occurrences. */
enum class repeat_policy {
    /// Apply every occurrence in input order and retain the last value.
    last_wins,
    /// Reject a second occurrence through any alias of the same field.
    error
};

namespace detail {

enum class annotation_kind {
    short_name,
    long_name,
    command_name,
    enum_name,
    enum_flags,
    count,
    subcommand,
    remainder,
    flatten,
    description,
    help_heading,
    value_name,
    on_repeat,
    negative_names,
    delimiter,
    min_items,
    size,
};

struct delimiter_text {
    static_text value;

    constexpr delimiter_text(no_delim_t) {}
    consteval delimiter_text(std::string_view text) : value(text) {}
    template <std::size_t N>
    consteval delimiter_text(const char (&text)[N]) : delimiter_text(std::string_view{text, N - 1}) {}
};

// Store the common payload of clap annotations for compile-time metadata extraction.
struct annotation {
    annotation_kind kind;
    static_text text{};
    char letter = '\0';
    bool inferred = false;
    // TODO: try to delete std::meta::info member to make annotation non-consteval struct
    std::meta::info constant{};
    repeat_policy repetition = repeat_policy::last_wins;
    bool enabled = false;
    std::size_t minimum = 0;
};

// Neither string nor string_view is structural. Keep the source type alongside the promoted bytes.
template <typename T>
struct text_constant {
    static_text text;
};

template <typename T>
consteval std::meta::info reflect_action_constant(const T &value) {
    if constexpr (std::is_array_v<T> && std::same_as<std::remove_extent_t<T>, char>)
        return std::meta::reflect_constant_array(value);
    else if constexpr (std::same_as<T, const char *>)
        return std::meta::reflect_constant(std::define_static_string(std::string_view{value}));
    else if constexpr (std::same_as<T, std::string> || std::same_as<T, std::string_view>)
        return std::meta::reflect_constant(text_constant<T>{static_text{value}});
    else
        return std::meta::reflect_constant(value);
}

// Create explicit name annotations and act as the marker for inferred names.
template <annotation_kind Kind>
struct name_factory {
    // Create an explicit short-name annotation whose action is inferred from the receiving field.
    consteval annotation operator()(char name) const
        requires(Kind == annotation_kind::short_name)
    {
        return {.kind = Kind, .letter = name};
    }

    // Create an explicit long, command or enumerator name with stable text storage.
    consteval annotation operator()(std::string_view name) const
        requires(Kind != annotation_kind::short_name)
    {
        return {.kind = Kind, .text = static_text{name}};
    }

    // Preserve the full literal spelling, including embedded nulls, for later schema checks.
    template <std::size_t N>
    consteval annotation operator()(const char (&name)[N]) const
        requires(Kind != annotation_kind::short_name)
    {
        return (*this)(std::string_view{name, N - 1});
    }

    // Bind a short alias to a typed constant assignment instead of consuming a value.
    template <typename T>
    consteval annotation operator()(char name, const T &value) const
        requires(Kind == annotation_kind::short_name)
    {
        return {.kind = Kind, .letter = name, .constant = reflect_action_constant(value)};
    }

    // Bind a long alias to a typed constant, preserving both its spelling and constant type.
    template <typename T>
    consteval annotation operator()(std::string_view name, const T &value) const
        requires(Kind == annotation_kind::long_name)
    {
        return {.kind = Kind, .text = static_text{name}, .constant = reflect_action_constant(value)};
    }

    // Preserve the full literal spelling when creating a constant-assigning long alias.
    template <std::size_t N, typename T>
    consteval annotation operator()(const char (&name)[N], const T &value) const
        requires(Kind == annotation_kind::long_name)
    {
        return (*this)(std::string_view{name, N - 1}, value);
    }
};

// Create text-bearing annotations with static storage.
template <annotation_kind Kind>
struct text_factory {
    // Store text in stable compile-time storage.
    consteval annotation operator()(std::string_view value) const { return {.kind = Kind, .text = static_text{value}}; }
    // Preserve the complete literal, including embedded nulls, in textual annotations.
    template <std::size_t N>
    consteval annotation operator()(const char (&value)[N]) const {
        return (*this)(std::string_view{value, N - 1});
    }
};

// Create annotations that override repetition handling for an individual field.
struct repeat_factory {
    // Record a field-level override of the global repetition policy.
    consteval annotation operator()(repeat_policy value) const {
        return {.kind = annotation_kind::on_repeat, .repetition = value};
    }
};

// Create annotations that enable or disable generated inverse Boolean aliases.
struct negative_factory {
    // Record a field-level override of automatic inverse Boolean name generation.
    consteval annotation operator()(bool enabled) const {
        return {.kind = annotation_kind::negative_names, .enabled = enabled};
    }
};

struct delimiter_factory {
    consteval annotation operator()(delimiter_text value) const {
        return {.kind = annotation_kind::delimiter, .text = value.value};
    }
};

struct min_items_factory {
    template <std::integral T>
    consteval annotation operator()(T value) const {
        return {.kind = annotation_kind::min_items,
                .enabled = std::in_range<std::size_t>(+value),
                .minimum = static_cast<std::size_t>(value)};
    }
};

} // namespace detail

/**
 * Declare a short-option alias on a field.
 *
 * @par Usage
 * - `[[=clap::short_arg]]` uses the first character of the field identifier as the name.
 * - `[[=clap::short_arg('v')]]` uses the given character as the name.
 * - `[[=clap::short_arg('q', constant)]]` assigns the given constant when the option occurs.
 *
 * @par Behavior
 * By default, the option takes one input value.
 * On a `bool` or `std::optional<bool>` field, it assigns true instead.
 * With @ref clap::count, it increments the field instead.
 * A constant argument overrides these actions for this name.
 * Flags, increments, and constant assignments take no input value.
 * The constant must be implicitly convertible to the field's value type.
 * See @ref parse-names for character array lengths and constant storage.
 *
 * @par Names
 * Names are single case-sensitive ASCII letters, digits or punctuation (`0x21`–`0x7E`),
 * excluding `-`.
 * Non-alphanumeric names must be explicit.
 * Omit the `-` prefix in the annotation.
 * Repeat the annotation to add distinct aliases.
 * Each name must be unique within the command's short options.
 *
 * @warning Conflicts with @ref clap::subcommand and @ref clap::remainder.
 * Constant assignments cannot target collections.
 * Named `std::vector<bool>` fields are not supported.
 */
inline constexpr detail::name_factory<detail::annotation_kind::short_name> short_arg{};

/**
 * Declare a long-option alias on a field.
 *
 * @par Usage
 * - `[[=clap::long_arg]]` converts the field identifier to a kebab-case name.
 * - `[[=clap::long_arg("output")]]` uses the given name unchanged.
 * - `[[=clap::long_arg("quiet", constant)]]` assigns the given constant when the option occurs.
 *
 * @par Behavior
 * By default, the option takes one input value.
 * On a `bool` or `std::optional<bool>` field, it assigns true instead.
 * With @ref clap::count, it increments the field instead.
 * A constant argument overrides these actions for this name.
 * Flags, increments, and constant assignments take no input value.
 * The constant must be implicitly convertible to the field's value type.
 * See @ref parse-names for character array lengths and constant storage.
 *
 * @par Names
 * Names are case-sensitive.
 * Omit the `--` prefix in the annotation.
 * Names must start with an ASCII letter or digit.
 * The remaining characters may be ASCII letters, digits, `-`, `_`, or `.`.
 * Repeat the annotation to add distinct aliases.
 * Each name must be unique within the command's long options.
 * This includes built-in names and names generated by @ref clap::negative_names and @ref clap::enum_flags.
 *
 * @warning Conflicts with @ref clap::subcommand and @ref clap::remainder.
 * Constant assignments cannot target collections.
 * Named `std::vector<bool>` fields are not supported.
 */
inline constexpr detail::name_factory<detail::annotation_kind::long_name> long_arg{};

/**
 * Declare a command name or alias on its type definition.
 *
 * @par Usage
 * - `[[=clap::command_name]]` includes the command's inferred name.
 * - `[[=clap::command_name("rm")]]` adds the given command name.
 *
 * @par Behavior
 * By default, the command name is the type identifier in kebab-case.
 * Explicit names replace this default.
 * Add the bare annotation to keep the inferred name too.
 * Repeat the annotation to add distinct aliases.
 * The first name is used in help.
 * Names follow the spelling rules of @ref clap::long_arg.
 * Names must be unique among the commands offered by one selector.
 * The built-in `help` subcommand reserves that name when @ref clap::settings::help is enabled.
 *
 * @warning This annotation belongs on command types, not fields or enumerators.
 */
inline constexpr detail::name_factory<detail::annotation_kind::command_name> command_name{};

/**
 * Declare a textual value alias on an enumerator.
 *
 * @par Usage
 * - `[[=clap::enum_name]]` includes the enumerator's inferred name.
 * - `[[=clap::enum_name("application/json")]]` adds the given text alias.
 *
 * @par Behavior
 * By default, the alias is the enumerator identifier in kebab-case.
 * Explicit aliases replace this default.
 * Add the bare annotation to keep the inferred alias too.
 * Repeat the annotation to add distinct aliases.
 * Aliases are matched exactly.
 * Matching is case-sensitive.
 * Aliases are not restricted to the option-name alphabet.
 * Each alias must be unique within the enum.
 * Equal enumerator values do not allow duplicate aliases.
 *
 * @warning Apply this to enumerators, not enum types or fields.
 */
inline constexpr detail::name_factory<detail::annotation_kind::enum_name> enum_name{};

/**
 * Declare one long option per enumerator on an `E` or `std::optional<E>` field.
 *
 * Use `[[=clap::enum_flags]]` once, alone or with @ref clap::short_arg and @ref clap::long_arg.
 * At this position, expand each enumerator in declaration order as `long_arg(name, value)`.
 * Each option assigns the enumerator without consuming input.
 * The name is its first @ref clap::enum_name alias (inferred by default).
 * The enum must be nonempty and each generated name must be a valid, unique long option.
 */
inline constexpr detail::annotation enum_flags{.kind = detail::annotation_kind::enum_flags};

/**
 * Make a named integral field a counter.
 *
 * Use `[[=clap::count]]` on an integral scalar field.
 * Give the field names with @ref clap::short_arg or @ref clap::long_arg.
 * Use this annotation at most once per field.
 *
 * @par Behavior
 * The counter starts at zero.
 * A member initializer does not change this starting value.
 * By default, each named occurrence increments the counter by one.
 * A name with a constant argument assigns that constant instead.
 * Neither action takes an input value.
 * Updates apply in input order.
 * Overflow produces an error.
 *
 * @warning Conflicts with @ref clap::subcommand, @ref clap::remainder, @ref clap::on_repeat,
 * @ref clap::negative_names, and @ref clap::value_name.
 * Boolean and character fields cannot be counters.
 * Positional, optional, and collection fields cannot be counters.
 */
inline constexpr detail::annotation count{.kind = detail::annotation_kind::count};

/**
 * Mark a variant field as a positional subcommand selector.
 *
 * Use `[[=clap::subcommand]]` on a `std::variant<Commands...>` field.
 * Each command alternative defines a child command.
 * Use @ref clap::command_name on a command definition to customize its names.
 *
 * @par Behavior
 * By default, command selection is required.
 * A leading `std::monostate` makes selection optional.
 * Leave it active on initialization to distinguish omission from explicit selection.
 * See @ref parse-initialization for selectors initialized by a flattened wrapper.
 * The command name selects the corresponding alternative.
 * The field stores the selected command's arguments.
 * With @ref clap::settings::help enabled and at least one child command,
 * the selector also recognizes `help [COMMAND...]`, returning help for the current
 * command or a descendant reached through successive child aliases, without selecting alternatives.
 *
 * @par Placement
 * Each command may have one selector.
 * Only required single positional fields may precede it.
 * No positional fields may follow it.
 *
 * @warning Conflicts with @ref clap::short_arg, @ref clap::long_arg, @ref clap::count, @ref clap::remainder,
 * @ref clap::on_repeat, and @ref clap::negative_names.
 * A member initializer is not allowed.
 */
inline constexpr detail::annotation subcommand{.kind = detail::annotation_kind::subcommand};

/**
 * Convert the remaining tokens into a positional vector.
 *
 * Use `[[=clap::remainder]]` on a `std::vector<T>` field.
 * `T` must satisfy the scalar scanner and vector element requirements in @ref parse-types.
 * The field must be the last positional field.
 * Each command may have one remainder field.
 *
 * @par Behavior
 * The field starts empty.
 * A member initializer does not supply default elements.
 * Capture starts as soon as all preceding positional fields are filled, including optional ones.
 * Before capture, the `--` separator ends option recognition but cannot skip a position or start capture.
 * Each remaining token is passed unchanged to @ref clap::scanner for `T`, producing one element.
 * Tokens are never delimiter-split.
 * Option names, command names, help requests, and `--` are ordinary scanner input.
 * Conversion stops at the first failure, retaining the whole token, its original index and the receiver's label.
 * Scanner exceptions propagate as described in @ref parse-ownership.
 *
 * @warning With no preceding position, capture starts immediately. Even enabled help options
 * are then data. Use an ancestor's `help [COMMAND...]` to request this command's help.
 * An immediately capturing root has no built-in help invocation.
 *
 * @warning Conflicts with @ref clap::short_arg, @ref clap::long_arg, @ref clap::count, @ref clap::subcommand,
 * @ref clap::on_repeat, and @ref clap::negative_names.
 * A positional collection or selector cannot precede this field.
 * A remainder with no preceding positional field conflicts with named fields in the same command.
 */
inline constexpr detail::annotation remainder{.kind = detail::annotation_kind::remainder};

/**
 * Expand an aggregate field into the containing command while retaining nested storage.
 *
 * Use `[[=clap::flatten]]` once on a public, named, nonstatic instance field.
 * Its type must be a value-initializable aggregate constructible from an rvalue
 * as described in @ref parse-structure. Empty aggregates are allowed.
 * Optional, vector, and variant wrappers are invalid.
 *
 * Expansion is recursive only at explicitly annotated aggregate boundaries,
 * depth-first at each field's declaration position. Leaves retain their ordinary
 * annotations, inferred names, value labels, and requiredness. Named arguments,
 * positionals, and subcommand selectors share the enclosing command's settings,
 * name namespaces, and complete positional layout; wrapper names add no prefix.
 * An explicit flatten takes precedence over a scalar scanner for the aggregate.
 * Without flatten, a user-defined value still requires its scalar scanner.
 *
 * Ordinary C++ initialization constructs the nested storage. A wrapper initializer
 * can supply absent values but does not make required leaves optional, supply input,
 * or select an initialized command alternative. Counter and remainder resets apply
 * to expanded leaves, including active child storage. Parsing assigns leaves directly.
 * Help lists expanded leaves without wrapper entries and never evaluates initializers.
 * Command metadata on the aggregate type does not describe or rename its enclosing command.
 *
 * @ref clap::help_heading may supply a scoped default heading for expanded leaves.
 * @warning Only help_heading may accompany flatten as another clap field annotation.
 * Foreign annotations remain ignored. All leaf and enclosing command restrictions apply.
 */
inline constexpr detail::annotation flatten{.kind = detail::annotation_kind::flatten};

/**
 * Supply static help text for a field, command type, or enumerator.
 *
 * Use `[[=clap::description("Output file.")]]` with exactly one text argument.
 * The text appears in generated help.
 * It does not affect the field's value or input handling.
 * Use this annotation at most once per declaration.
 *
 * @warning The text argument is required.
 */
inline constexpr detail::text_factory<detail::annotation_kind::description> description{};

/**
 * Categorize an argument or a command's entry in its parent's help.
 *
 * Use `[[=clap::help_heading("Connection:")]]` at most once, with exactly one
 * literal or string_view argument. Text is verbatim, including punctuation,
 * newlines and embedded nulls. An explicit empty heading renders an empty line;
 * absence selects the standard category.
 *
 * Applies to named options, counters, positionals, remainders, selectors,
 * flattened fields, and command types, without changing parsing or field roles.
 * On flatten, descendants inherit the heading recursively: nested wrappers and
 * individual leaves override it, including with empty text. Siblings retain
 * their enclosing default. Type metadata on a flattened aggregate is not inherited.
 * Inheritance stops at command boundaries. A selector's heading categorizes its
 * Arguments entry; child type headings categorize entries in Commands.
 * A command's heading affects only its parent entry, never its own help page.
 *
 * Arguments, Options and Commands group independently: the standard category
 * comes first, then explicit categories in first-appearance order, preserving
 * declaration order within each category. Equal heading bytes coalesce within
 * each kind; an explicit standard title remains a distinct category.
 *
 * @warning Invalid on enumerators, enum types, methods, static fields and other
 * non-argument declarations. The text argument is required.
 */
inline constexpr detail::text_factory<detail::annotation_kind::help_heading> help_heading{};

/**
 * Override a field's value label in help and diagnostics.
 *
 * Use `[[=clap::value_name("FILE")]]` with exactly one text argument.
 * Use this annotation at most once per field.
 *
 * @par Behavior
 * By default, the placeholder is the uppercased, underscore-separated field name.
 * The supplied text replaces that placeholder, even when empty or shared by multiple fields.
 * Diagnostics identify positional receivers by this label and named arguments by their option spellings.
 * On a collection, the label describes an element.
 * With @ref clap::remainder, it labels the captured sequence.
 * With @ref clap::subcommand, it labels the command choice.
 * On named fields, it appears only on names that take an input value.
 *
 * @warning Conflicts with Boolean flags, @ref clap::count counters, and constant-only named fields.
 * The text argument is required.
 */
inline constexpr detail::text_factory<detail::annotation_kind::value_name> value_name{};

/**
 * Override repetition handling for an ordinary named single value or flag.
 *
 * @par Usage
 * - `[[=clap::on_repeat(clap::repeat_policy::error)]]` rejects repeated occurrences.
 * - `[[=clap::on_repeat(clap::repeat_policy::last_wins)]]` keeps the last assigned value.
 *
 * @par Behavior
 * By default, the field follows @ref clap::settings::on_repeat.
 * This annotation overrides that setting for one field.
 * All aliases of the field share the policy.
 * Constant assignments also count as occurrences.
 * A member initializer does not count as an occurrence.
 * Use this annotation at most once per field.
 *
 * @warning Conflicts with @ref clap::count counters, collections, positionals, @ref clap::subcommand selectors,
 * and @ref clap::remainder fields.
 * The policy argument is required.
 */
inline constexpr detail::repeat_factory on_repeat{};

/**
 * Override automatic inverse long-name generation for a Boolean flag.
 *
 * @par Usage
 * - `[[=clap::negative_names(true)]]` enables inverse long names for the field.
 * - `[[=clap::negative_names(false)]]` disables inverse name generation for the field.
 *
 * @par Behavior
 * By default, the field follows @ref clap::settings::negative_names.
 * This annotation overrides that setting for one field.
 * Each long name that assigns true gains a `no-` alias that assigns false.
 * An explicit constant gains an inverse only if its implicit conversion to `bool`
 * yields true at compile time. Runtime-only conversions remain valid.
 * Short names do not gain inverse aliases.
 * Explicit aliases are always retained.
 * Use this annotation at most once on a named `bool` or `std::optional<bool>` field.
 *
 * @warning Conflicts with @ref clap::count counters, collections, positionals, @ref clap::subcommand selectors,
 * and @ref clap::remainder fields.
 * Generated names must not duplicate other long names in the command.
 * The Boolean argument is required.
 */
inline constexpr detail::negative_factory negative_names{};

/**
 * Override delimiter splitting for an ordinary vector field.
 *
 * Use `[[=clap::delimiter(";")]]` to split each input token at a semicolon.
 * An enabled delimiter must be a one-byte string. Longer strings are rejected at compile time.
 * Use `[[=clap::no_delim]]`, `[[=clap::delimiter(clap::no_delim)]]`, or
 * `[[=clap::delimiter("")]]` to keep each token as one element.
 * Without this annotation, the field follows @ref clap::settings::delimiter.
 * An explicit delimiter enables splitting even when globally disabled.
 * Setting @ref clap::settings::split_after_separator to false suppresses even an explicit
 * delimiter for positional tokens following the `--` separator.
 *
 * @par Behavior
 * Applies to named and positional `std::vector<T>` fields.
 * Split at each occurrence from left to right, preserving empty elements and whitespace.
 * An empty input token supplies one empty element.
 * Each element is converted by @ref clap::scanner; the first failure stops parsing.
 * Quoting and escape sequences have no special meaning during splitting.
 * Elements from all occurrences append in input order, including duplicates.
 * Initializer replacement follows the vector rules in @ref parse-types.
 * For a positional vector followed by required singles, a token containing the enabled delimiter
 * and preceding tokens in the vector/suffix region belong to the vector, as described in @ref parse-positionals.
 * Disabled splitting gives delimiter text no special routing role.
 *
 * @warning Use this annotation at most once per ordinary vector field.
 * The shorthand @ref clap::no_delim counts as the same annotation.
 * It conflicts with @ref clap::remainder and is invalid on other receiver types.
 * The delimiter argument is required.
 */
inline constexpr detail::delimiter_factory delimiter{};

/**
 * Require a minimum number of supplied elements in an ordinary positional vector.
 *
 * Use `[[=clap::min_items(n)]]` once on a positional `std::vector<T>` field.
 * The argument must be a nonnegative integer representable by `std::size_t`.
 * Omission and `min_items(0)` permit zero supplied elements.
 *
 * @par Behavior
 * Count supplied elements after delimiter splitting, including empty pieces accepted by the scanner.
 * Initializer elements do not count; replacement follows the vector rules in @ref parse-types.
 * Positional operands supply the vector's minimum before any following required single positions.
 * A split token belongs wholly to the vector, even when it exceeds the minimum.
 * With minimum one on `sources` followed by `destination`, no operands reports too few source items;
 * one operand reports missing destination. With minimum two, `a,b out` supplies both sources and destination.
 * Normal completion reports an unmet minimum as @ref clap::parse_errc::too_few_values,
 * identifying the receiver, minimum and supplied count, without an input location or scanner cause.
 *
 * @par Placement
 * Existing positional layout rules remain in effect.
 * Optional/defaulted single positions before a trailing vector remain valid and receive operands first.
 * When required single positions follow the vector, all single positions before and after it must be required.
 *
 * @warning Invalid on named vectors, scalar or optional fields, selectors, counters, and remainders.
 * The integer argument is required.
 */
inline constexpr detail::min_items_factory min_items{};

} // namespace clap

#endif
