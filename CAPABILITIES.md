# 1 Scope

This document defines `clap`'s agreed target behavior for API design, implementation,
tests, and the future README:

- It describes the target, not an inventory of implemented features.
- Implementation differences do not override agreed requirements.
- A missing feature does not authorize work beyond the requested task.
- Illustrative annotation syntax is not an approved API.
- Open decisions in Section 12 require agreement before work depends on them;
  independent work can proceed without resolving them.

The goal is to cover common and moderately specialized CLI practices with little
configuration and deterministic parsing. Token assignment follows the grammar,
not guessed intent; failed conversions never reassign tokens. Lexical recognition,
such as identifying a negative number, is not speculative conversion.

Examples omit includes and boilerplate. Constant, negative, subcommand, and raw
remainder annotations are illustrative. Commands beginning with `app` show
invocations; shell syntax is not parsed by the library.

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

The basic forms are `T`, `std::optional<T>`, and `std::vector<T>`, where `T` is a
supported scalar, enum, or user-defined type with a converter.

Nested forms such as `optional<vector<T>>`, `vector<optional<T>>`,
`optional<optional<T>>`, and `vector<vector<T>>` are forbidden. Other containers,
including `set` and `array`, are not initially supported structural forms.

Being a range does not make a type a collection: strings, paths, and custom
ranges with converters remain single values.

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
| Counter | Zero, ignoring the member initializer |
| Raw remainder receiver | Empty when nothing is captured; ignore the member initializer |

For example, absent `optional<int> limit = 10` preserves ten. A field such as
`std::string input;` is still required: default construction is not an explicit
CLI default.

No separate requiredness override has been adopted. A vector alone does not
impose a minimum length.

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

Command names are also inferred in kebab-case, can be explicitly configured,
and can have aliases such as `remove` and `rm`. They are matched exactly and
are unique among the alternatives of one parent.

## 3.3 Negative Flag Names

Boolean negative forms require explicit field or global enablement, with a
field-level override. Generation creates `--no-<name>` for every positive long
alias, never a negative short alias.

Users can instead declare custom negative names, such as `--disable-color`, and
negative short aliases. The configuration/replacement API is still open.

Generated names undergo normal collision checks. English prefixes do not imply
actions: explicit `no-` or `disable-` names are not automatically negative.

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

Every assignment is immediately converted and checked against user value
constraints, including constants, appended elements, and counter updates.
For `threads` constrained to `1..64`:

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

Floating-point values use a decimal point and decimal exponent, including forms
such as `1.5`, `.5`, `1.`, `1e3`, and `-2.5e-2`.

Hexadecimal, binary, digit separators, `inf`, and `nan` are not accepted by the
initial standard converters. Arithmetic and conversion overflow are errors,
not wrapping or saturating operations.

## 5.3 Boolean Values

Textual Boolean conversion accepts exactly `0`, `1`, `true`, `false`, `t`, and
`f`, with ASCII case-insensitivity for letters. `True` and `F` are valid;
`yes`, `no`, `on`, and `off` are not.

This converter applies to positional Booleans and their optional or collection
forms. Named Boolean fields instead use the zero-value actions in Section 6.2.

## 5.4 Enums and User-Defined Values

Enums are supported by matching exact enumerator identifiers, case-sensitively:

```cpp
enum class LogLevel { Error, Info, VeryVerbose };

struct Args {
    [[=clap::long_arg]]
    LogLevel level = LogLevel::Info;
};
```

`app --level VeryVerbose` selects `LogLevel::VeryVerbose`. The integer underlying
an enum is not automatically a textual alternative. Unknown enum names are
errors. Enum spellings should also be customizable through C++26 annotations on
enumerators; the annotation interface is still open.

A user converter has a compile-time-checked contract: consume one complete value
and return an object or error, without accessing remaining tokens or mutating an
existing field. No default constructor is required, and failures never reassign
tokens. The library does not guess between constructors, stream extraction, or
other operations.

```cpp
struct Port {
    unsigned value;
    explicit Port(unsigned value) : value(value) {}
};

struct Args {
    [[=clap::long_arg]]
    Port port;
};
```

An appropriate converter can map `--port 8080` to `Port{8080}` and reject
`--port 70000`. Its signature, customization, and error protocol remain open.

# 6 Actions and Repeated Occurrences

## 6.1 Single Values and Constant Actions

For ordinary single fields and flags, the last assignment wins across aliases.
A repeat-rejection policy is configurable globally or per field; its API is open.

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
| `app --format Json` | `Format::Json` |
| `app --json --yaml` | `Format::Yaml` |
| `app --yaml --format Text` | `Format::Text` |

Consumption is fixed per spelling: one for `--format`, zero for `--json` and
`--yaml`. `--json=false` is an error. Without a default, an ordinary single field
remains required even if all its spellings assign constants.

Constant actions on collections are forbidden. A `vector<Format>` receives
elements through occurrences such as `--format Text --format Json`, not through
zero-value `--json` actions.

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

Selection can be required or explicitly optional. No selection is distinct from
default-constructing the first variant; automatic default dispatch is unsupported.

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

A policy making `--` an ordinary positional token is allowed only through
explicit configuration; it is never selected implicitly.

## 9.2 Capture After a Separator

A command can instead configure `--` to send all remaining tokens to a dedicated
raw receiver rather than ordinary positions:

```cpp
struct Args {
    [[=clap::long_arg]] bool verbose;
    std::vector<std::string> files;

    [[=clap::after_separator]]
    std::vector<std::string> forwarded;
};
```

```sh
app --verbose a -- --jobs=4 --target all
```

The result is `verbose == true`, `files == {"a"}`, and
`forwarded == {"--jobs=4", "--target", "all"}`.

The trigger is excluded; subsequent separators are preserved. Without a trigger,
the receiver is empty. Earlier unclaimed tokens are not forwarded, and required
fields or command selection remain required.

## 9.3 Annotated Positional Raw Tail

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

## 9.4 Raw Preservation and Precedence

Both raw forms preserve exactly the captured tokens: no `=` splitting, conversion,
name checking, or injected defaults. No tokens means an empty vector.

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

Each command gets `-h` and `--help` by default, with configurable names or
disablement. Name conflicts are declaration errors: a user `--help` requires
renaming or disabling the built-in spelling.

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

Version reporting is an analogous terminal request, enabled only explicitly.
The application supplies its version; the library does not substitute its own.

# 11 Errors and Library Boundaries

The main interface stops on the first error without returning partial arguments.
Its outcomes are parsed arguments, help/version requests, or errors; their C++
representation remains open.

The core never prints, calls `exit`, or modifies `argv`. Rendering, streams, and
exit behavior belong to the application; a future convenience layer may combine
them without changing this contract.

Invalid declarations, including name conflicts and unsupported combinations,
should be rejected at compile time wherever possible, separately from input
errors. Runtime checks cover grammar, conversion, and individual values, not
application business rules or filesystem-based guesses.

# 12 TODO

## 12.1 Deferred Extensions

These are outside the initial feature set, not authorization to implement them:

- [ ] Revisit multi-value occurrences, fixed groups (`--point 10 20`), and comma
  splitting.
- [ ] Revisit structural containers beyond `vector` and custom integer-like counters.
- [ ] Revisit additional numeric formats, including hexadecimal.
- [ ] Revisit Unicode names.

Nested wrappers, positional skipping, and rejected layouts remain restrictions,
not implicit extension points.

## 12.2 API and Open Decisions

Resolve each item before implementing dependent behavior; unaffected work need
not wait:

- [ ] Design policies. Global/field customization is agreed; command-level
  overrides, settings inheritance, and compile-time configuration are proposals
  requiring approval, not consequences of option scope.
- [ ] Define annotations for constant/negative actions and raw receivers.
- [ ] Define command selection, its absent state, and enumerator customization.
- [ ] Define converter and individual validator contracts and customization.
- [ ] Define supported scalar types, string ownership/lifetimes, and member constraints.
- [ ] Specify remaining numeric lexical and kebab-case edge cases.
- [ ] Define constant compatibility and range checks.
- [ ] Decide when/how defaults undergo user validation.
- [ ] Decide which nondefault repetition policies apply to mixed counter actions.
- [ ] Decide whether raw receiving mechanisms can coexist in one schema.
- [ ] Resolve immediate raw capture versus otherwise unreachable built-in help.
- [ ] Define parse outcomes, diagnostic payloads, and help rendering customization.
- [ ] Derive implementation/test coverage for supported and rejected forms,
  initialization, actions, and boundaries, including aliases/repetitions,
  invalid-then-valid input, option-looking values, short groups, command scopes,
  help/errors, and separators versus raw capture.
