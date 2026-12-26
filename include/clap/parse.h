#ifndef CLAP_PARSE_H
#define CLAP_PARSE_H

#include <clap/detail/input.h>
#include <clap/detail/nothrow.h>
#include <clap/detail/parse.h>
#include <clap/help.h>
#include <clap/parse_error.h>
#include <clap/settings.h>

namespace clap {

/**
 * Parse the tokens after `argv[0]` without modifying input, printing, or exiting.
 *
 * @returns `clap::parse_result<Args, Settings>`. Check the `std::expected` for a `clap::parse_error`,
 * then the `std::variant` for the populated `Args` or a `clap::help_request`.
 * No partial arguments are returned.
 *
 * Keep input bytes alive and unchanged while using borrowed values such as `std::string_view`,
 * inspecting error locations, or formatting errors. Help text has static lifetime.
 * Ordinary C++ exceptions from initialization, scanning, allocation, or assignment propagate.
 *
 * @tparam Args Root command aggregate. `Args{}` runs before parsing, even for help.
 * @tparam Settings A `clap::settings` value for the entire command tree.
 * @tparam Help Compile-time help formatter, defaulting to `clap::default_help`.
 * @param argc Number of entries in `argv`, including the skipped program entry.
 * @param argv Already separated tokens. Quoting and shell expansion belong to the caller.
 *
 * @pre `argc >= 0`. For `argc > 1`, entries `argv[1]` through `argv[argc - 1]` must be readable
 * and point to null-terminated strings valid during the call. Otherwise `argv` may be null.
 * Neither `argv[0]` nor `argv[argc]` is read.
 *
 * @pre `Args` and every child command meet the declaration requirements in @ref parsing-rules
 * in `clap/parse.h`. The compiler checks them when instantiating the parser.
 */
template <typename Args, settings Settings = settings{}, auto Help = default_help{}>
parse_result<Args, Settings> parse(int argc, const char *const *argv) noexcept(nothrow_parseable<Args, Settings>) {
    return detail::parse_input<Args, Settings, Help>(detail::token_cursor{argc, argv});
}

} // namespace clap

/**
 * @page parsing-rules Parsing rules
 *
 * @tableofcontents
 *
 * @ref clap::parse checks the entire command tree at compile time. At runtime it initializes the root,
 * routes tokens to fields, and checks for missing arguments when input ends.
 *
 * @section parse-structure Argument structure
 * - Each command is an aggregate with valid value initialization and construction from an rvalue.
 *   User-declared constructors, bases, unions, and anonymous unions are not supported.
 *   Copy construction and whole-structure assignment are not required.
 * - Every instance field is public and named.
 *   References, cv-qualified fields, bit-fields, and C-arrays are not supported.
 *   Every instance field must have a supported receiver type and role, or be a
 *   @ref clap::flatten aggregate satisfying these same structure requirements.
 * - Methods, static fields, and nested types do not receive tokens.
 *   Argument annotations cannot be applied to non-argument members.
 *   Nested command types may carry command metadata.
 * - Known annotations must satisfy the target and conflict rules in their declarations.
 *   Foreign annotations do not affect parsing.
 *   Naming annotations may repeat with distinct names.
 *   All other `clap` annotations may occur at most once on a declaration.
 *
 * @section parse-layout Roles and declaration order
 * - @ref clap::flatten substitutes its aggregate's fields at its declaration
 *   position, recursively at explicitly annotated boundaries, depth-first.
 *   Expanded leaves share the enclosing command's names, settings, occurrence
 *   state, and positional layout; wrappers are not argument receivers.
 *   Names and value labels are inferred from leaf identifiers without prefixes.
 * - A field is positional by default.
 *   @ref clap::description, @ref clap::value_name, and @ref clap::help_heading do not change this role.
 *   @ref clap::short_arg, @ref clap::long_arg, and @ref clap::enum_flags make it named.
 * - @ref clap::count modifies a named field.
 *   @ref clap::subcommand and @ref clap::remainder select special positional roles.
 *   These three role annotations are mutually exclusive.
 *   Selectors and remainders cannot have option aliases.
 * - Only positional fields determine positional order.
 *   Named fields may be interleaved in the declaration.
 *   Required single positionals precede optional single positionals.
 * - Each command may have only one of: an ordinary positional vector, a subcommand selector, or a remainder.
 *   A selector or remainder must be the last positional field.
 *   An ordinary vector may be last, including after optional single positionals,
 *   or may be followed by one or more required single positionals.
 *   If any positions follow the vector, all single positionals before and after it must be required.
 *   A selector permits only required single positionals before it.
 *   An immediate remainder permits no named fields in the same command.
 * - There is no separate fixed limit on single positionals, named fields, or named collections.
 *   Name uniqueness still limits the available aliases.
 *   Child commands follow these rules independently.
 *
 * @section parse-names Names and alias actions
 * - Option spellings follow @ref clap::short_arg and @ref clap::long_arg.
 *   Matching is exact and case-sensitive.
 *   Abbreviations are not inferred.
 * - Short names and long names occupy separate namespaces within each command.
 *   Each spelling must be unique even among aliases of one field.
 *   Collision checks include inferred and generated names and enabled help names.
 *   Parent and child commands may reuse option names.
 * - Command aliases follow @ref clap::command_name and are unique within one selector.
 *   An enabled built-in `help` subcommand reserves its name in that selector.
 *   Enumerator aliases follow @ref clap::enum_name and are unique within one enum.
 * - Distinct aliases of one field may have different actions.
 *   They are not mutually exclusive by default.
 *   @ref clap::on_repeat controls repeated occurrences across all aliases.
 * - Alias constants must be implicitly convertible to the unwrapped value type.
 *   Ordinary implicit conversions apply, including narrowing numeric conversions.
 *   A `char[N]` constant must end in a null byte and is passed as a const array reference.
 *   Conversion to `std::string` or `std::string_view` stops at the first null byte.
 *   To preserve embedded nulls, supply an explicitly sized string or view of the
 *   appropriate type. A `const char*` must point to a null-terminated
 *   string readable at compile time. Mutable `char*` constants are not supported.
 *   Collections cannot have constant actions.
 *
 * @section parse-types Type-derived behavior and requirements
 * - An ordinary `T` receives one value.
 *   Without a member initializer, it is required.
 *   An explicit member initializer makes it optional and supplies its absent value.
 *   Default construction alone does not make a field optional.
 * - `std::optional<T>` permits absence.
 *   Without a member initializer, its absent value is `std::nullopt`.
 *   An initializer is preserved when the field is absent.
 *   Supplied input assigns a `T`.
 * - `std::vector<T>` permits zero or more values by default.
 *   @ref clap::min_items requires a minimum number of supplied elements for an ordinary positional vector.
 *   Initializer elements do not satisfy that minimum.
 *   Without a member initializer, its absent value is empty.
 *   An initializer is preserved until the first supplied element replaces its contents.
 *   Later elements append in input order.
 *   A named occurrence consumes one input token.
 *   A positional vector consumes positional values not reserved for its required single suffix, if any.
 *   Unless splitting is disabled, each token is split at the single byte specified by
 *   @ref clap::settings::delimiter or its field override @ref clap::delimiter.
 *   Delimited and repeated occurrences accumulate together, preserving duplicates.
 *   For @ref clap::remainder, initialization and whole-token consumption follow that annotation instead.
 * - Named `bool` and `std::optional<bool>` are zero-value flags.
 *   Their alias actions follow @ref clap::long_arg and @ref clap::short_arg.
 *   A named `bool` without a member initializer is false when absent.
 *   Named `std::vector<bool>` is forbidden.
 *   Positional Boolean receivers use textual conversion through @ref clap::scanner.
 * - `T` must support @ref clap::scanner with the documented result type.
 *   Scalar and optional receivers must accept assignment from `T&&`.
 *   Vector elements must support construction from `T&&` and insertion into the vector.
 *   Nested optional, vector, and variant wrappers are not supported.
 * - `std::variant<Commands...>` is supported only with @ref clap::subcommand.
 *   A single `std::monostate` is permitted only as its first alternative.
 *   Selector initialization and requiredness follow that annotation.
 * - Strings are scalar values.
 *   Other containers and user-defined ranges are not automatic collections.
 *   They require an explicit scalar scanner.
 *   Built-in formats and supported scalar types are listed in @ref clap::scanner.
 *
 * @section parse-initialization Initialization
 * - `Args{}` is evaluated before any token is read, including help requests.
 *   Member initializers execute normally.
 *   This includes nested storage under @ref clap::flatten. A wrapper initializer
 *   may supply absent values but does not change leaf requiredness or count as input.
 *   Leaf assignments access the actual nested storage directly.
 *   Later assignments do not recalculate other fields' initializers.
 * - Counters and remainders are then reset according to @ref clap::count and @ref clap::remainder.
 *   This includes expanded nested fields and active child storage.
 *   A valueless selector has no child to reset.
 *   Explicit selection can construct its requested alternative normally.
 * - Selecting an already constructed command alternative reuses its instance.
 *   Selecting another alternative value-initializes it and applies the same resets.
 *   Variant storage alone does not count as command selection.
 *   If a flattened wrapper initializes an optional selector to a child, omitting the command retains
 *   that child after resets without checking its required fields. Explicit selection checks them.
 *
 * @section parse-routing Token routing in precedence order
 * - **Pending option value:** a value-taking spelling consumes its attached text or exactly the next token.
 *   The consumed text is not recognized as an option, command, separator, or help request.
 *   Empty text is a supplied value.
 *   No next token is a missing-value error.
 * - **Active raw remainder:** @ref clap::remainder captures as soon as all preceding positions are filled,
 *   including optional ones. With no preceding positions, capture starts immediately.
 *   Capture takes precedence over every remaining recognition rule, including help and `--`.
 *   Each whole token is converted through the element scanner without delimiter splitting.
 *   An ordinary positional vector does not activate raw capture.
 * - **Separator:** outside raw capture and option values, the first `--` is removed.
 *   It disables option and subcommand recognition, including help, for the remaining invocation.
 *   Later `--` tokens are positional data.
 *   By default, positional vectors still split tokens. With @ref clap::settings::split_after_separator
 *   set to false, subsequent tokens have no active delimiter, even with a field override.
 *   The separator itself does not assign or discard pending suffix candidates.
 *   Positional conversion and missing-requirement checks still apply.
 * - **Long option:** while recognition is enabled, `--name` selects an exact long alias.
 *   `--name=value` splits at the first `=`.
 *   Zero-value actions reject this attached-value form.
 *   Unknown names are errors without positional fallback.
 * - **Short group:** while recognition is enabled, every single-hyphen token longer than `-`
 *   is processed left to right.
 *   Zero-value actions continue the group.
 *   The first value-taking alias consumes the entire remaining suffix or the next token.
 *   `=` has no special meaning in a short suffix.
 *   Unknown group members are errors without positional fallback.
 * - **Positional token:** a lone `-` and other unclassified tokens are positional.
 *
 * @section parse-positionals Positional and command routing
 * - Ordinary positions fill left to right in declaration order.
 *   Optional positions receive tokens before a trailing vector.
 *   Defaults do not cause positions to be skipped.
 *   Conversion failure never retries a token against another field.
 * - A positional vector receives enough whole tokens to satisfy @ref clap::min_items before its required suffix.
 *   The minimum counts supplied elements after delimiter splitting; a token is never divided between fields.
 *   The required suffix receives the final remaining positional tokens, one per field in declaration order.
 *   If too few tokens are available, the first suffix fields receive them and later fields remain missing.
 *   A token containing the vector's enabled delimiter, and all preceding tokens in the vector/suffix region,
 *   belong to the vector. Only tokens after the last such token can supply the suffix.
 *   Disabled splitting removes this restriction. Prefix fields and named option values are unaffected.
 * - Named options may occur before, between, or after ordinary positional values while recognition is enabled.
 * - At a selector's position, a command alias selects the child described by @ref clap::subcommand.
 *   When enabled, the built-in `help [COMMAND...]` subcommand instead requests help
 *   for the active command or a descendant reached through successive child aliases.
 *   An unknown command name is an error.
 *   After selection, only the child's options and positional layout apply.
 *   Parent option lookup does not resume.
 * - Input with no remaining positional receiver is an unexpected-argument error.
 *
 * @section parse-actions Actions, conversion, and repetition
 * - Each option spelling selects the action documented by @ref clap::short_arg or @ref clap::long_arg.
 *   @ref clap::count controls counter updates.
 *   @ref clap::settings::negative_names controls generated Boolean aliases.
 * - Text assignments invoke @ref clap::scanner for the unwrapped value type.
 *   Ordinary vectors apply any enabled splitting before scanning each element in order.
 *   Remainders scan each whole token once.
 *   A split-element failure identifies the exact scanner input within the original token.
 *   Constants and counter updates bypass scanning.
 *   In vector/required-suffix layouts, an option error or help request may take precedence
 *   over an invalid positional value earlier in the input.
 *   Later input cannot repair an earlier error.
 * - @ref clap::settings::on_repeat supplies the ordinary named single-value policy.
 *   @ref clap::on_repeat overrides it for one field.
 *   Collection accumulation and counter actions are independent of this policy.
 *
 * @section parse-help Help requests
 * - @ref clap::settings::help and @ref clap::settings::help_names control help recognition.
 *   The help option takes no value and follows the routing rules above.
 *   It returns help for the active command immediately, even before required positional arguments,
 *   ignoring remaining tokens.
 * - The `help` subcommand is recognized only at a selector, after any preceding positional arguments.
 *   Alone it returns the active command's help. Each subsequent token must exactly match a
 *   case-sensitive child alias of the current target. The final target's help uses its canonical path
 *   and is identical to its help option's text, including `help [COMMAND...]` where available.
 *   An alias not found among a target's children reports @ref clap::parse_errc::unknown_command.
 *   After a command without children, the first extra token reports @ref clap::parse_errc::unexpected_argument.
 *   Both errors retain the token's original index and text.
 *   No options or separators are interpreted within the help subcommand.
 *   Neither option spellings nor the built-in `help` are child aliases.
 *   Target help does not select, initialize, or parse commands along the path.
 *   Required arguments along that path need no values. Normal root initialization still occurs.
 *   This lets an ancestor's `help` reach a command whose immediate @ref clap::remainder
 *   captures its own help option.
 * - Successful help requests return without checking missing requirements.
 *   Earlier encountered input errors still take precedence.
 * - Help uses static command names from @ref clap::command_name rather than `argv[0]`.
 *   @ref clap::description and @ref clap::help_heading affect help presentation only.
 *   @ref clap::value_name also supplies the receiver label in diagnostics.
 *   Runtime member defaults are not inserted into help.
 *
 * @section parse-generated-help Generated help
 * - Help text is generated at compile time without evaluating member initializers.
 *   Calling @ref clap::parse still performs the initialization described above.
 * - For each target, `Help` is invoked as a const callable at compile time with that target's actual
 *   @ref clap::help_schema and its canonical `std::string_view` path.
 *   The returned owned `std::string` is promoted to static lifetime.
 * - The @ref clap::default_help policy contains Usage and categorized Arguments, Options, and Commands
 *   detail sections as applicable. Child Usage shows each ancestor's required options and positional
 *   prefix before the selected child's canonical name. Detail sections describe only the target.
 *   Within each category, entries follow expanded declaration order or, for commands, variant-alternative order.
 *   See @ref clap::help_heading for grouping and inheritance.
 *   Help includes aliases, positional order, requiredness, vector minima, value placeholders, repeatability,
 *   textual enum choices, subcommands, and descriptions. Constant-only options and custom scanners
 *   have no reflected choices list.
 *   Enum choices omit aliases containing null bytes or a vector delimiter that always splits input
 *   or routes it away from a positional suffix.
 *   Positional aliases usable only after `--` disables option recognition or splitting are marked as such.
 *   Field and section customization is available through @ref clap::default_help.
 *   The layout does not adapt to terminal width.
 * - Help rendering allocations occur only at compile time and do not affect the parser's `noexcept` specification.
 *
 * @section parse-completion Completion and diagnostics
 * - Parsing stops at the first input error without returning partial arguments.
 *   Within an occurrence, syntax and value availability precede repetition checks.
 *   Repetition checks precede conversion.
 * - Normal completion checks missing required fields and unmet vector minima in declaration order.
 *   A selected child is checked before its parent.
 *   Help requests bypass these checks.
 * - Failure categories are defined by @ref clap::parse_errc.
 *   Errors for supplied input carry an @ref clap::input_location; completion errors have none.
 *   A token reaching a command selector after `--` reports @ref clap::parse_errc::command_recognition_disabled.
 *   An unmet positional vector minimum reports @ref clap::parse_errc::too_few_values.
 *   Inspect scanner causes via @ref clap::parse_error::cause and supplied element counts
 *   via @ref clap::parse_error::supplied.
 *   @ref clap::parse_error::context preserves the original routing context for buffered operands.
 *   Missing positionals use the context at end of input; missing options use ordinary option grammar.
 *   @ref clap::parse_error::starts_attached_value distinguishes the beginning of an attached value
 *   from a separate operand or later split piece, even if their bytes and offsets coincide.
 * - Diagnostic choices reflect which values can reach the field in that context.
 *   Command choices include enabled `help` last, except in a help path. After `--` no command is selectable.
 *   Built-in enum choices exclude aliases containing null bytes or a delimiter that would split the value
 *   or route it to a preceding vector. An option-like positional alias such as `-no` needs `--` as a whole
 *   token but can occur in a later split element such as `on,-no` without it.
 *
 * @section parse-ownership Ownership and exceptions
 * - `std::string` results own their text.
 *   Text scanned into `std::string_view` borrows the input bytes, including delimiter-separated pieces.
 *   Keep those bytes alive and unchanged while the views are used; the input pointer array need not remain alive.
 *   String views assigned by constant aliases refer to static storage.
 *   Custom scanners may also return borrowing values, as documented by @ref clap::scanner.
 *   Help text has static lifetime.
 *   @ref clap::parse_error borrows the responsible token while reading its location or formatting the error.
 *   Custom scanner messages have their own
 *   lifetime requirements under @ref clap::scan_error. The result of @ref clap::parse_error::to_string
 *   owns its text independently of both.
 * - Input errors are returned through @ref clap::parse_result.
 *   Ordinary C++ exceptions from initialization, scanning, allocation, or assignment propagate.
 * - Parsing does not print, exit, or modify `argv`.
 *   Application-specific cross-field checks belong to the caller.
 *
 * @section parse-noexcept Noexcept requirements
 * - For a valid declaration, parsing is `noexcept` exactly when every required operation is nonthrowing.
 *   This includes `Args{}`, nested member and wrapper initializers, destruction,
 *   and construction of the result from `Args&&`.
 * - Field operations include textual scanning, assignment, constant actions, counter updates,
 *   collection clearing and insertion, and raw capture.
 *   Textual conversion uses the exception specification of `clap::scanner<T>::scan`.
 *   Expanded leaves under @ref clap::flatten follow these same requirements.
 * - Every selectable child command is checked recursively.
 *   The result does not depend on input tokens or the command selected at runtime.
 * - Scalar and optional receivers can satisfy these requirements.
 *   `std::string_view` scanning and assignment are nonthrowing.
 *   `std::string` receivers, vector receivers, and raw tails may allocate and do not satisfy them.
 * - Help and structured input errors introduce no throwing operations.
 *   @ref clap::parse_error::to_string is a separate, potentially allocating operation.
 * - Inspecting the exception specification requires valid declarations for the root
 *   and every selectable child command.
 */

#endif
