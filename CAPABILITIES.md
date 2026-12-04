# 1 Scope

This document defines `clap`'s agreed target behavior and API for implementation,
tests, and the [README](README.md):

- It describes the target, not an inventory of implemented features.
- Implementation differences do not override agreed requirements.
- A missing feature does not authorize work beyond the requested task.
- The API specified here is agreed but not necessarily implemented; illustrative
  help layout or deferred API proposals are not additional requirements.
- Open decisions in [todo.md](todo.md) require agreement before work depends on them;
  independent work can proceed without resolving them.

The goal is to cover common and moderately specialized CLI practices with little
configuration and deterministic parsing. Token assignment follows the grammar,
not guessed intent; failed conversions never reassign tokens. Lexical recognition,
such as identifying a negative number, is not speculative conversion.

Examples omit includes and boilerplate. Commands beginning with `app` show
invocations; shell syntax is not parsed by the library. Unless stated otherwise,
examples assume C++ initialization completes normally.

# 2 Declaring Arguments

## 2.1 Fields and Addressing

An argument structure contains fields that receive parsed results. A field
without a naming annotation is positional; naming annotations make it named.

```cpp
struct Args {
    std::string input;

    [[=clap::short_arg('o'), =clap::long_arg]]
    std::string output;
};
```

```sh
app source.txt --output result.txt
```

Both fields are required; the result is `input == "source.txt"` and
`output == "result.txt"`.

Several spellings can target one field with different actions. Field policies
apply across its aliases, not independently to each name.

## 2.2 Types and Structural Forms

The initial forms are `T`, `std::optional<T>`, and `std::vector<T>`, with these
built-in value types:

| Type | Textual representation |
| --- | --- |
| `short`, `int`, `long`, `long long`, and their unsigned forms | Decimal integer |
| `signed char`, `unsigned char` | Decimal integer within the type's range |
| `float`, `double`, `long double` | Decimal floating-point value |
| `char` | Exactly one byte, not a decoded Unicode character |
| `bool` | Flag or textual Boolean, depending on addressing |
| `std::string` | Unmodified, owned text |
| Enum | Enumerator identifier or declared text alias |

Aliases follow their underlying C++ types, including `int8_t`/`uint8_t` when
they alias signed/unsigned `char`. Wide character types, `char8_t`, `char16_t`,
and `char32_t` are not initial built-in receivers.

Built-in string results, including raw tails, own their contents independently
of the input. Borrowing string types (`string_view`, raw pointers) are not built-in
receivers. User-defined values require an explicit `clap::scanner<T>`
specialization (Section 5.4); it may return a borrowing type at the user's
discretion. User validator APIs remain deferred.

`optional<T>` and `vector<T>` are structural wrappers around a scanned value.
Nested forms such as `optional<vector<T>>`, `vector<optional<T>>`,
`optional<optional<T>>`, and `vector<vector<T>>` are forbidden. Other containers,
including `set` and `array`, are not initially supported structural forms.

Being a range does not make a type a collection. Strings are single values;
custom ranges remain scalar receivers and require an explicit scanner.

Named `bool` and named `optional<bool>` are flags, not textual Boolean options.
Named `vector<bool>` is forbidden. Positional `bool`, `optional<bool>`, and
`vector<bool>` are textual values and use the Boolean converter in Section 5.3.

## 2.3 Absence and Initializers

Most single-value fields are required; exceptions provide an absent result:

| Field | Result when absent |
| --- | --- |
| Ordinary single value without an initializer | Error |
| Ordinary single value with an initializer | Preserve the initializer |
| `optional<T>` without an initializer | `nullopt` |
| `optional<T>` with an initializer | Preserve the initializer |
| Named `bool` without an initializer | `false` |
| Named `bool` with an initializer | Preserve the initializer |
| Ordinary `vector<T>` without an initializer | Empty vector |
| Ordinary `vector<T>` with an initializer | Preserve the initializer |
| Counter | Zero after initialization |
| Raw remainder receiver | Empty when nothing is captured |

For example, absent `optional<int> limit = 10` preserves ten. A field such as
`std::string input;` is still required: default construction is not an explicit
CLI default.

No separate requiredness override has been adopted. A vector alone does not
impose a minimum length.

## 2.4 Structure and Initialization

Each argument/command type is an aggregate with public non-static fields,
valid `Args{}`, and move construction. Copying or assigning the whole structure
is not required. User-declared constructors, bases, unions, and anonymous unions
are excluded. Fields cannot be references, cv-qualified, bit-fields, or C-arrays.
Methods, static fields, and nested types do not participate.

Every instance field needs a supported role and type; unsupported fields are
errors, not silently skipped. There is no initial `ignore` annotation.

Before reading tokens, parsing creates `Args{}` and then resets counter values
to zero and raw tails to empty. C++ member initializers still execute, including
ones whose values these resets discard. Requiredness is tracked separately:
an implicitly initialized zero or empty string does not satisfy a required field.

CLI assignments never recalculate other fields:

```cpp
struct Args {
    [[=clap::long_arg]] unsigned threads = 4;
    [[=clap::long_arg]] unsigned queue = threads * 2;
};
```

`app --threads 8` returns `threads == 8`, `queue == 8`, not sixteen.
Defaults also execute before help, version, and input-error outcomes.
Initializer exceptions are ordinary C++ exceptions (Section 11).
Resetting traverses only active command storage. If an initializer leaves a
selector valueless after catching an exception, there is no child to reset;
explicit command selection can construct the requested alternative normally.

# 3 Names and Aliases

## 3.1 Explicit and Inferred Names

Short names are single ASCII letters, `a` through `z` or `A` through `Z`.
Digits are forbidden. Long names contain ASCII letters, digits, `-`, `_`, or `.`
and start with a letter or digit. Names are case-sensitive, nonempty, and are
declared without their `-` or `--` prefix.

Explicit long names are unchanged: `log-level`, `log_level`, `log.level`, and
`LogLevel` are distinct. Unicode names are not initially supported; string
contents are unrestricted by the name alphabet.

An implicit long name is derived from the field identifier in kebab-case:
`outputFile` becomes `output-file`, and `__number_of_lines` becomes
`number-of-lines`. An implicit short name is literally the first character of
the identifier.

Thus implicit long and short names for `outputFile` are `--output-file` and `-o`.
Invalid or conflicting inferred names are errors, with no alternate-letter
search or invented suffix. Implicit `short_arg` on `_threads` is invalid.

## 3.2 Aliases and Uniqueness

A field can have multiple short and long aliases:

```cpp
struct Args {
    [[=clap::short_arg('o'), =clap::long_arg,
      =clap::long_arg("out")]]
    std::string output;
};
```

All three names address `output`. Abbreviations are never automatic: `--out`
works only because it was declared.

Names are unique within a command, even for the same field. Short `-o` and long
`--o` are distinct. Commands, including parents and children, have separate
namespaces because their option scopes do not overlap.

Command names use the same alphabet and first-character rule as long option names,
for both explicit aliases and inferred names. They follow this inference/replacement
pattern:

```cpp
struct [[=clap::command_name, =clap::command_name("rm")]] Remove {};
```

Without name annotations, infer kebab-case from the type. Explicit names replace
that default; a bare `command_name` includes the inferred name as well. The
example accepts `remove` and `rm`; `command_name("delete")` alone accepts only
`delete`. Names are exact and unique among one parent's alternatives.

The first name is canonical for static help, even when invoked through an alias:
`app rm --help` shows a canonical `app remove` invocation. Command metadata is
placed on the type definition, with name order taken from that declaration.

## 3.3 Negative Flag Names

Boolean negative forms require `settings.negative_names = true` or a field's
`negative_names(true)`. A field override wins. Generation creates `--no-<name>`
for every positive long alias, never a negative short alias.

For a custom inverse, declare `long_arg("disable-color", false)` and disable
generation with `negative_names(false)` if it should replace `--no-color`.
Without that override, both names exist. Explicit negative short aliases use
`short_arg('C', false)`. The generation switch never disables explicit names.

Generated names undergo normal collision checks. English prefixes do not imply
actions: explicit `no-` or `disable-` names are not automatically negative.

## 3.4 Descriptions and Value Labels

`description("...")` supplies static help text on fields, command types, or
enumerators. It does not change addressing, requiredness, or conversion.

`value_name("FILE")` changes only a field's help placeholder. By default,
derive it from the field's kebab-case name, uppercased with underscores:
`outputFile` becomes `OUTPUT_FILE`. It labels an element for collections and
the captured sequence for raw tails, and can label a command selector.

For mixed actions, show the placeholder only on value-taking names, such as
`--format FORMAT`, not `--json`. A label on a field with no input-value
consumption, including a Boolean flag or counter, is a declaration error.

## 3.5 Annotation Multiplicity

`short_arg`, `long_arg`, `command_name`, and `enum_name` may repeat to add distinct
names. `description`, `value_name`, `count`, `subcommand`, `remainder`, `on_repeat`,
and `negative_names` are singletons. Repeating a singleton is a compile-time
error even with identical values; CLI repetition policy does not resolve it.
Known annotations on inapplicable targets are errors, not ignored settings.
Users write the annotation factories; their backing types (such as `*_t`)
are not fixed customization interfaces.

# 4 Parsing Named Arguments

## 4.1 Values and Token Boundaries

A value-taking long option accepts `--output result.txt` or
`--output=result.txt`. Attached values split at the first `=` only:
`--output=a=b` supplies `"a=b"`.

Otherwise it consumes exactly the next token, never recognizing that token as
an option, subcommand, help request, or separator.

| Input | Interpretation |
| --- | --- |
| `--output --color` | The output value is `"--color"` |
| `--offset -10` | The offset value is `"-10"` |
| `--output --` | The output value is `"--"`; no separator is processed |
| `--output` at end of input | Missing-value error |
| `--output ""` | A supplied empty value |
| `--output=` | A supplied empty value |

Empty and missing values are distinct; the converter decides whether empty is
valid. The shell, not `clap`, processes quotes.

Each occurrence takes one value: `--include a b` assigns only `a`; `b` remains
positional. Multi-value occurrences and comma splitting are deferred.

## 4.2 Short Options and Groups

Short options accept a separate value or an attached suffix: `-o file` and
`-ofile`. A single `-` can introduce a group, scanned from left to right.
Zero-value actions continue the group. The first value-taking option consumes
the entire remaining suffix, or the next token if the suffix is empty.

Given a `-v` counter, a `-q` flag, and a value-taking `-o`:

| Input | Effect |
| --- | --- |
| `-vqo file` | Increment `v`, set `q`, assign `"file"` to `o` |
| `-vqofile` | The same actions, with attached output `"file"` |
| `-vv -o file` | Increment `v` twice, assign `"file"` to `o` |
| `-o-vq` | Assign `"-vq"` to `o`; no `v` or `q` action |
| `-vo --` | Increment `v`, assign `"--"` to `o` |

`=` is not special in short forms. `-o=file` supplies `"=file"` and `-o=`
supplies `"="`. Use `-o ""` for an empty short-option value.

A zero-value flag does not accept an attached value. For example, `-q=false`
attempts to continue the short group with the invalid name `=`, and is an error.
Likewise, `--color=false` is not a Boolean flag assignment.

## 4.3 Positionals and Unknown Options

Within the active command, named options can appear before, between, or after
ordinary positional arguments:

```cpp
struct Args {
    std::string source;
    std::string destination;
    [[=clap::long_arg]] bool verbose;
};
```

`app --verbose a b`, `app a --verbose b`, and `app a b --verbose` are equivalent,
except when separators or raw capture change recognition (Section 9).

An unknown long name, short name, or member of a short group is an error,
not a positional fallback. A lone `-` is an ordinary positional value. The
library does not automatically turn it into stdin or stdout.

Negative decimal numeric tokens, including `-10`, `-0.5`, `-.5`, and `-1e3`,
are treated as positional values rather than short groups. Recognition is
lexical and independent of the receiving type or representable range:
`-10` can populate a string, while `-1e3` assigned to an integer produces a
conversion error, not another parsing attempt.

Malformed numeric-looking tokens do not receive that exemption. For example,
`-10file` is an option-syntax error; it can be passed literally after `--`.

# 5 Converting and Checking Values

## 5.1 General Rules

Conversion consumes the entire value without trimming or system-locale
dependence. For integers, `12workers`, `" 12 "`, empty input, and out-of-range
values are errors.

Strings preserve the supplied content. The library does not automatically open
files or check that paths exist.

Textual conversion uses `clap::scanner<T>::scan(std::string_view)`, returning
`std::expected<T, clap::scan_error>`. Ordinary input failures are returned through
the expected error, not exceptions. Built-in malformed-value messages remain
`"Invalid value"`; `char` width failures have a specific one-byte diagnostic.
Empty input to a nonstring, nonenum built-in scanner yields `end_of_input`.
Strings accept empty input; enum text matching is unchanged.

Every input assignment is immediately converted and checked; later input cannot
rescue an invalid earlier value. Constants, appended elements, and counter
updates are also checked immediately, but constant actions, counters, and raw
capture do not invoke scanners. User validation remains a planned capability,
not an approved `validate` interface. For an eventual `threads` constraint of
`1..64`, the required behavior is:

| Input | Outcome |
| --- | --- |
| `--threads 2 --threads 4` | Four under the default repetition policy |
| `--threads invalid --threads 4` | Conversion error at `invalid` |
| `--threads 0 --threads 4` | Constraint error at zero |

A later valid assignment never hides an earlier invalid one.

The application checks cross-field dependencies, exclusions, and alternative
groups after parsing; these are outside the library's responsibility.

## 5.2 Numbers

Integers use decimal notation. Signed integers accept a sign. Leading zeroes do
not select octal: `010` means ten. Unsigned values reject a minus sign, including
`-0`; there is no modular conversion of negative or out-of-range input.
Unsigned values currently accept leading `+`; this decision is provisional
and will be revisited (see [todo.md](todo.md)).

Floating-point values use a decimal point and decimal exponent, including forms
such as `1.5`, `.5`, `1.`, `1e3`, and `-2.5e-2`.

Hexadecimal, binary, digit separators, `inf`, and `nan` are not accepted by the
initial standard converters. Arithmetic and conversion overflow are errors,
not wrapping or saturating operations.
Floating-point conversion follows `std::from_chars` for the receiving type.
Successful results, including subnormals and signed zero, are retained.
An out-of-range result, whether overflow or underflow, is an invalid-value error.
Numeric scan causes distinguish `value_positive_overflow`,
`value_negative_overflow`, `value_positive_underflow`, and
`value_negative_underflow` by direction and sign; this categorization does not
replace `std::from_chars` as the floating-point conversion authority.

## 5.3 Boolean Values

Textual Boolean conversion accepts exactly `0`, `1`, `true`, `false`, `t`, and
`f`, with ASCII case-insensitivity for letters. `True` and `F` are valid;
`yes`, `no`, `on`, and `off` are not.

This converter applies to positional Booleans and their optional or collection
forms. Named Boolean fields instead use the zero-value actions in Section 6.2.

## 5.4 Enums and User-Defined Values

Enums match enumerator text aliases exactly and case-sensitively. By default an
enumerator alias is its identifier in kebab-case, like an implicit long name:

```cpp
enum class LogLevel { Error, Info, VeryVerbose };

struct Args {
    [[=clap::long_arg]]
    LogLevel level = LogLevel::Info;
};
```

`app --level very-verbose` selects `LogLevel::VeryVerbose`. Underlying integers
are not automatic text alternatives. Customize enumerators with `enum_name`:

```cpp
enum class Format {
    Text,
    Json [[=clap::enum_name,
           =clap::enum_name("application/json"),
           =clap::description("JSON output.")]],
    Yaml
};
```

Explicit aliases replace the inferred name; a bare `enum_name` includes it. The
example accepts `text`, `json`, `application/json`, and `yaml`, but not `Text`,
`Json`, or `Yaml`. Duplicate text aliases within an enum are schema errors, even
if their underlying values coincide. Aliases are values, not option names, so
the option alphabet does not restrict them.

User conversion consumes one complete value and produces an object or error,
without consuming other tokens or selecting a different field. Specialize the
public `clap::scanner<T>` with a static
`std::expected<T, clap::scan_error> scan(std::string_view)` function. The library
provides specializations for the built-in types listed in Section 2.2, including
strings and enums. There is no constructor or stream-extraction inference.

Scanners are available through `<clap/parse.h>` and `<clap/clap.h>`.
The separate public `<clap/scan_error.h>` defines
`class scan_error` with this complete unscoped `enum code`:

- `end_of_input`
- `invalid_scanned_value`
- `invalid_literal`
- `invalid_fill`
- `length_too_short`
- `value_positive_overflow`
- `value_negative_overflow`
- `value_positive_underflow`
- `value_negative_underflow`

Its constructor `scan_error(enum code, const char*)` and accessors `code()` and
`msg()` are `constexpr noexcept`. The message is a borrowed, caller-owned,
null-terminated `const char*`: no allocation or copy occurs, and static lifetime
is not required. The caller must preserve its storage for every use of the error
and any diagnostic view referring to it.

User validators remain deferred; `converter<T>`, `convert_with`, and `validate`
are not approved APIs.

# 6 Actions and Repeated Occurrences

## 6.1 Single Values and Constant Actions

Ordinary named singles and flags default to `repeat_policy::last_wins` across
aliases. Choose `repeat_policy::error` through `settings.on_repeat` or a field's
`on_repeat(...)` annotation. Field settings override global settings.

Thus `app -o first --out second` produces `output == "second"` after checking
both assignments.

An individual spelling can assign a constant instead of consuming a value.
Constants are not restricted to Boolean fields:

```cpp
enum class Format { Text, Json, Yaml };

struct Args {
    [[=clap::long_arg("format"),
      =clap::long_arg("json", Format::Json),
      =clap::long_arg("yaml", Format::Yaml)]]
    Format format = Format::Text;
};
```

| Invocation | Result |
| --- | --- |
| `app` | `Format::Text` |
| `app --format json` | `Format::Json` |
| `app --json --yaml` | `Format::Yaml` |
| `app --yaml --format text` | `Format::Text` |

Consumption is fixed per spelling: one for `--format`, zero for `--json` and
`--yaml`. `--json=false` is an error. Without a default, an ordinary single field
remains required even if all its spellings assign constants.

Constant actions on collections are forbidden. A `vector<Format>` receives
elements through occurrences such as `--format text --format json`, not through
zero-value `--json` actions.

The second argument of `long_arg(name, constant)` or `short_arg(name, constant)`
sets the action for that spelling only. Otherwise a Boolean name sets true,
a counter name increments, and other names consume one value.

Constant compatibility is checked at schema construction in compile time,
against `T` for an `optional<T>` field, without textual conversion:

| Target | Constant | Compatibility |
| --- | --- | --- |
| `unsigned` | `0` | Valid |
| `unsigned` | `-1` | Invalid |
| `int` | `1.5` | Invalid |
| `double` | `3` | Valid |
| `float` | `3.14` | Invalid loss of precision; use `3.14f` |
| `bool` | `false` / `0` | Valid / invalid: Boolean constants must be `bool` |
| `Format` | `Format::Json` / `"Json"` / `1` | Valid / invalid / invalid |
| `std::string` | `"result.txt"` | Valid |

Identical types are compatible; cross-numeric conversions must represent the
particular value without loss. Enums require their own type. Strings accept
literals or supported compile-time text. Custom-type constant rules remain
part of the deferred customization work.

## 6.2 Boolean Flags

A positive flag assigns `true`; a negative alias assigns `false`. Neither
toggles the previous value or takes a textual value.

```cpp
struct Args {
    [[=clap::long_arg("color"),
      =clap::long_arg("no-color", false),
      =clap::long_arg("disable-color", false)]]
    bool color = true;
};
```

`--color` leaves this field true; `--color --disable-color` sets it false;
`--no-color --color` sets it true. Opposite actions follow the repetition policy.
An initializer is not an occurrence and cannot conflict with an assignment.

An `optional<bool>` flag distinguishes absence from either explicit choice:

| Invocation | Result without an initializer |
| --- | --- |
| `app` | `nullopt` |
| `app --color` | `true` |
| `app --no-color` | `false` |
| `app --color --no-color` | `false` |

## 6.3 Counters

A counter is a named single integral field. `countable_type` initially wraps
`std::integral`; validation also excludes `bool` and all character types,
including signed/unsigned `char`. Custom integer-like counters are deferred.

Counters cannot be positional, optional, or collections. Floating-point,
string, and enum counters are forbidden. Their ordinary names increment by one
and take no value:

```cpp
struct Args {
    [[=clap::short_arg('v'), =clap::long_arg, =clap::count]]
    unsigned verbose = 3;
};
```

`app -v --verbose -v` produces three, and absence produces zero despite the
initializer. Aliases update one counter.

Explicit names can assign any compatible constant, not just zero. If `--debug`
sets three and `--quiet` sets zero:

| Input | Counter result |
| --- | --- |
| `-v --debug -v` | Four |
| `-vv --quiet -v` | One |

Actions execute in input order, not by discarding earlier increments.
Every update is checked; overflow is an error.

## 6.4 Collections

Named collections append one element per occurrence, preserving input order.
Aliases append to the same collection.

```cpp
struct Args {
    [[=clap::long_arg]]
    std::vector<std::string> include = {"system"};
};
```

| Invocation | Result |
| --- | --- |
| `app` | `{"system"}` |
| `app --include user` | `{"user"}` |
| `app --include first --include second` | `{"first", "second"}` |
| `app --include ""` | `{""}` |

The first element replaces defaults, then elements append. An empty element is
not an empty collection. Accumulation differs from repeated scalar assignment.

## 6.5 Settings and Applicability

There are two levels: compile-time `settings` for a parse invocation and its
command tree, then field annotations overriding applicable settings. There is
no initial command-type policy layer or settings-inheritance API.

```cpp
constexpr clap::settings options{
    .on_repeat = clap::repeat_policy::error,
    .negative_names = true,
};

struct Args {
    [[=clap::long_arg,
      =clap::on_repeat(clap::repeat_policy::last_wins)]]
    unsigned threads = 4;

    [[=clap::long_arg, =clap::negative_names(false)]]
    bool color;
};
```

`on_repeat` applies only to ordinary named singles/flags. Global repeat rejection
does not disable collection accumulation or counter actions. An explicit
`on_repeat` on a counter, collection, positional, selector, or raw tail is an
error. Explicit `negative_names` is restricted to Boolean flag fields.

# 7 Positional Layout

Only positional fields determine their order; interleaved named fields do not.

The layout is required singles, optional singles, then at most one trailing
collection. Required-after-optional, multiple collections, or ordinary positions
after a collection are invalid.

```cpp
struct Args {
    std::string input;
    std::optional<std::string> format;
    std::optional<std::string> encoding;
};
```

| Invocation | `input` | `format` | `encoding` |
| --- | --- | --- | --- |
| `app file` | `"file"` | `nullopt` | `nullopt` |
| `app file json` | `"file"` | `"json"` | `nullopt` |
| `app file json utf8` | `"file"` | `"json"` | `"utf8"` |

Positions are filled left to right without skipping. To set only `encoding`,
it must instead be exposed as a named field.

An initializer does not change this allocation. Given `input`, then
`int retries = 3`, then `optional<string> label`, `app file important` fails
to convert `important` to `int`; it does not skip `retries`.

Optional singles before a collection get their tokens first:

```cpp
struct Args {
    std::string operation;
    std::optional<std::string> primary;
    std::vector<std::string> additional;
};
```

`app copy a b c` produces `"copy"`, `"a"`, and `{"b", "c"}`.
`app copy` produces `"copy"`, `nullopt`, and an empty vector.

The system does not reserve a required tail after a collection. A declaration
representing `sources... destination` is not supported by this positional model.

# 8 Commands and Subcommands

## 8.1 Selection

A subcommand selects the next schema at a fixed positional point, without
searching arbitrary input or retrying conversions.

```cpp
struct Add {
    std::vector<std::string> files;
};

struct List {
    [[=clap::long_arg]] bool all;
};

struct Args {
    [[=clap::long_arg]] bool verbose;

    [[=clap::subcommand]]
    std::variant<Add, List> command;
};
```

`app add a b` selects `Add` with `files == {"a", "b"}`.
`app list --all` selects `List`. `app unknown` reports an unknown command.
`app add list` stays in `Add` and supplies `"list"` as a file.

`subcommand` marks a `variant` selector. Without `monostate`, selection is
required; one `monostate` as the first alternative explicitly permits no choice:

```cpp
[[=clap::subcommand]]
std::variant<std::monostate, Add, List> command;
```

Absent selection returns `monostate`. No `optional<variant<...>>` selector is
provided. An explicit member initializer on a selector is forbidden; defaults
belong inside command types. The first alternative constructed by C++ for a
required variant is storage state, not user selection or default dispatch.
If that already constructed alternative is subsequently selected, reuse its
instance rather than reconstructing it or rerunning its member initializers.

## 8.2 Parent Positions and Option Scope

Required single positional fields of the parent are filled before its selector.
If `repository` precedes the selector, `app repo add file` fills it with `"repo"`
and then selects `Add`. `app add list` instead fills it with `"add"` and selects
`List`.

Optional positional fields and positional collections before a selector are
forbidden. There are no parent positional fields after the selector. A schema
has at most one selector, but a child can contain its own selector for nesting.

Parent options stop at selection. Only child options are then recognized, with
no parent fallback. The same spelling can address different fields across the
boundary; if absent in the child, it is unknown there.

Named collections and counters can precede selection:
`--define a=1 --define b=2 build` has fixed consumption per occurrence, unlike
an unsupported unbounded list consumed by one occurrence.

# 9 Separators and Raw Remainders

## 9.1 Ordinary `--`

By default, `--` is removed and disables recognition of options, short groups,
help, and subcommands for the entire remaining invocation.

Selected positional receivers still convert values; further `--` tokens are
literal. Required fields and command selection cannot be bypassed.

For positional `source`, `destination`, and a named `verbose` flag:

```sh
app -- --verbose b
```

produces `source == "--verbose"`, `destination == "b"`, and `verbose == false`.
In contrast, `app -- run` does not select a required `run` subcommand.

An explicit switch to make `--` ordinary data has no agreed initial API spelling
([todo.md](todo.md)); there is no implicit policy change.

## 9.2 Annotated Positional Raw Tail

An annotated raw tail ends recognition immediately when preceding positions
are filled, unlike an ordinary vector that allows interspersed options:

```cpp
struct Run {
    [[=clap::long_arg]] std::string name = "";
    std::string image;

    [[=clap::remainder]]
    std::vector<std::string> command;
};
```

```sh
app run --name demo ubuntu --name other
```

The result is `name == "demo"`, `image == "ubuntu"`, and
`command == {"--name", "other"}`.

The receiver is the last positional field and has type `vector<string>`.
Without a positional prefix, raw capture starts immediately; declaring named
arguments in that same schema is invalid because they would be unreachable.
Built-in help/version requests may remain enabled in such a schema: they are
unreachable and their spellings are raw data, not requests. Their presence alone
does not invalidate the schema.

There is at most one raw receiver per command. It cannot carry names or `count`,
or follow an ordinary variadic positional collection. `remainder` is the only
initial capture marker; a separate delimiter-triggered receiver is deferred.
Thus an ordinary `files... -- forwarded...` split into two fields is not part
of the initial API. Ordinary `--` never changes the receiving field.

## 9.3 Raw Preservation and Precedence

Raw capture preserves exactly the tokens: no `=` splitting, conversion, name
checking, or injected defaults. No tokens means an empty vector.

Once positional raw capture has started, even `--` is literal:

| Invocation for `Run` | `image` | `command` |
| --- | --- | --- |
| `app run ubuntu -- echo --help` | `"ubuntu"` | `{"--", "echo", "--help"}` |
| `app run -- ubuntu echo --help` | `"ubuntu"` | `{"echo", "--help"}` |

The second row processes the separator before raw capture. A required named
value takes precedence over separator handling (Section 4.1).

# 10 Help and Version Requests

Help is generated from the command schema: names and aliases, positions,
requiredness, value placeholders, repeatability, subcommands, and user-provided
descriptions.

The text is generated at compile time into static storage:

```cpp
namespace clap {
struct help_request { std::string_view text; };
struct version_request { std::string_view text; };
}
```

No `format_help` call is needed. Help uses compile-time canonical command names,
not runtime `argv[0]`. Layout is static; runtime terminal width and dynamic
formatting are not initial features. Generation does not evaluate member
initializers, but calling `parse` still creates `Args{}` before recognizing help.
Actual runtime defaults are not automatically inserted into help.

The initial static layout uses Usage, Arguments, Options, and Commands sections
as applicable. It has no public layout-customization interface.

Each command gets `-h` and `--help` by default. `settings.help = false` disables
the built-in request; `help_names` replaces its names:

```cpp
constexpr clap::settings options{
    .help_names = {
        clap::short_arg('H'),
        clap::long_arg("usage"),
    },
    .version = "app 1.2.3",
    .version_names = {
        clap::short_arg('V'),
        clap::long_arg("version"),
    },
};
```

These are ordinary initializer lists, not a `clap::names` factory. Built-in name
lists require explicit names without constant actions, use normal name checks,
and must be nonempty when the request is enabled. Normalize them and their
strings into stable compile-time data, not borrowed temporary initializer lists.
Name conflicts are declaration errors, not overrides.

A recognized help request immediately returns a separate outcome for the
current command, not fabricated argument values. Missing requirements do not
prevent help; earlier errors remain errors, and later input is ignored.

| Invocation | Outcome |
| --- | --- |
| `app --help` | Root help |
| `app run --help` | Help for `run` |
| `app --help run` | Root help; do not select `run` |
| `app --color --help` | Help after a valid zero-value flag |
| `app --unknown --help` | Earlier unknown-option error |
| `app --threads invalid --help` | Earlier conversion or validation error |
| `app --help --unknown` | Help; ignore remaining input |
| `app --output --help` | Assign `"--help"` to `output`; no help request |
| `app -- --help` | Positional data, subject to the positional layout |
| `app run image --help` with an active raw tail | Preserve `"--help"` in the tail |

Help is not discovered by scanning the entire invocation in advance.

Supplying `settings.version` enables a terminal version request at the root
only. Otherwise it is disabled. Its default name is `--version` (no short name);
`version_names` replaces that list. The application supplies the entire text,
never the library's version. Parent version lookup does not leak into children.

# 11 Errors and Library Boundaries

## 11.1 Entry Points and Results

The agreed interface in namespace `clap` is:

```cpp
struct parse_error; // Defined below.

template <typename Args>
using parse_result = std::expected<
    std::variant<Args, help_request, version_request>, parse_error>;

template <typename Args, settings Settings = settings{}>
parse_result<Args> parse(int argc, const char* const* argv)
    noexcept(nothrow_parseable<Args, Settings>);

template <typename Args, settings Settings = settings{}>
parse_result<Args> parse(std::span<const std::string_view> arguments)
    noexcept(nothrow_parseable<Args, Settings>);
```

The first overload skips `argv[0]`; the second receives argument tokens only.
There is no single-command-string overload or shell tokenizer. Built-in argument
results own their strings. Help and version text have static lifetime. Error
context may borrow input token bytes, which must remain alive and unchanged
while that context is used. The input pointer/view array need not remain alive.

The result type is independent of enabled built-ins. Help/version are successful
control outcomes, not `Args` with missing values or errors. On input error,
parsing stops immediately and returns no partial `Args`.

## 11.2 Diagnostics

```cpp
namespace clap {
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
    std::optional<std::size_t> argument_index;
    std::string_view reason;
    std::string_view context;
    std::optional<scan_error> cause{};

    std::string to_string() const;
};
}
```

Error construction is nonallocating and nonthrowing. A scan failure has
`code == parse_errc::invalid_value`, retains the scanner error in `cause`, and
sets `reason` to a view of `cause->msg()`. Its context and index follow the same
rules as other input errors. Non-scan errors have `cause == nullopt` and static
human-readable reason text. A custom scanner's message storage must outlive
uses of both `cause` and `reason`; storing the cause does not own its message.
`context` refers to static schema text or borrows the offending input token.
`to_string()` returns an owned string containing
`reason + ": " + context`, preserving the diagnostic wording and all context
bytes; this formatting operation may allocate and throw.

The index refers to the original input sequence, or is `nullopt` when no specific token exists:

| Source | Error token | Index |
| --- | --- | --- |
| `argv = {"app", "--threads", "bad"}` | `"bad"` | 2 |
| `argv = {"app", "--threads=bad"}` | `"--threads=bad"` | 1 |
| `argv = {"app", "--threads"}` | `"--threads"` (missing value) | 1 |
| Token span `{"--threads", "bad"}` | `"bad"` | 1 |
| Missing required argument with no responsible token | None | `nullopt` |

Report only the first input error. Within one occurrence, check syntax and
value availability before repetition policy, then perform conversion. Missing
requirements are checked in field declaration order after normal input completion.
For nested commands, finish the selected child before checking its parent.
Terminal help/version outcomes bypass missing-requirement checks.

## 11.3 Exceptions and Side Effects

The core never prints, calls `exit`, or modifies `argv`. Rendering, streams, and
exit behavior belong to the application; a future convenience layer may combine
them without changing this contract.

For a valid schema, the public concept `nothrow_parseable<Args, Settings>` checks
whether all operations required by parsing are nonthrowing. `Settings` defaults
to `settings{}`. Both `parse` overloads are `noexcept` exactly when this concept
is satisfied. Declaration validation occurs only in the `parse_input` schema
path, where invalid schemas remain compile-time errors. The concept is for valid
schemas only and does not perform declaration validation.

The check includes `Args{}` with its member initializers and destruction,
construction of the returned argument value from `Args&&`, textual conversion,
field assignment, collection insertion and clearing, constant actions, and
every selectable child command recursively. It does not depend on the input
tokens or on which command will actually be selected.

Nonallocating scalar/optional schemas with nonthrowing initialization and
transfer satisfy the concept. String receivers, vector receivers and raw tails
may allocate and do not satisfy it. Help, version and structured input errors
introduce no throwing operations. `parse_error::to_string()` is separate and
may throw.

For textual conversion, the exception check uses
`noexcept(scanner<T>::scan(...))`, alongside the other required operations.
Built-in numeric, Boolean, character and enum scanning remains nonthrowing;
string scanning may allocate.

For potentially throwing schemas, initializer/constructor failures, allocation
failures, and other ordinary C++ exceptions propagate; they are not caught
universally and relabeled as invalid CLI input. An initializer can therefore
throw before even `--help` is read.

Invalid declarations, including name conflicts and unsupported combinations,
should be rejected at compile time wherever possible, separately from input
errors. Runtime checks cover grammar, conversion, and individual values, not
application business rules or filesystem-based guesses.

# 12 Implementation status and remaining work

See [todo.md](todo.md) for implementation status, open decisions and deferred
extensions. This document specifies target behavior, not implementation status.
