# clap

A C++26 reflection-based command-line argument library with a header-based public
API and no runtime dependencies. Development and builds use Nix; see
[BUILD.md](BUILD.md).

> **Implementation status:** the initial parser feature set is implemented.
> `parse` supports built-in conversion (including enums),
> optional values, collections, constant actions,
> counters, repetition policies, nested commands, separators and raw capture.
> Help is generated at compile time using canonical command paths. Input errors
> retain original token indices.
> User-defined values use explicit `scanner<T>` specializations; validators remain
> deferred. Unsigned integers accept leading `+`.
> Floating-point range handling
> follows `std::from_chars`, including errors for out-of-range underflow.

`<clap/clap.h>` remains the umbrella header. Annotations and compile-time settings
can also be included separately through `<clap/annotations.h>` and
`<clap/settings.h>`. `<clap/scanner.h>` forward-declares the `clap::scanner<T>`
customization template; its built-in specializations, parsing, and result types
are available through `<clap/parse.h>`. Scan errors are also available separately
through `<clap/scan_error.h>`. Internal field metadata remains in `clap::detail`,
in `<clap/detail/schema.h>`.

## Capabilities

- Declare arguments as aggregate fields, using C++26 annotations for names,
  aliases, descriptions, value labels, and actions.
- Parse owned strings, borrowed `std::string_view` values, `std::filesystem::path`, standard numeric types,
  single-byte characters, Booleans, and enums with optional annotated text aliases, or explicitly specialize
  `clap::scanner<T>` for a custom value type.
- Use required/defaulted single values, `optional<T>`, and `vector<T>`.
- Split ordinary collection tokens with a configurable delimiter (comma by default).
- Follow an ordinary positional vector with required single positional values.
- Assign constants through zero-value names, including positive/negative Boolean
  flags and enum selectors. Counters combine increments and constant assignments.
- Intermix ordinary positions and options, group short options, select nested
  subcommands, and explicitly capture a raw trailing argument sequence.
- Configure compile-time global policies and field-level overrides.
- Return arguments, static help, version text, or structured errors without
  printing, exiting, or modifying the input.

Parsing follows the grammar without conversion-based backtracking. Required
option values consume the next token even if it resembles an option or `--`.
Unknown names are errors. Long-name abbreviations are not automatic.

The initial API deliberately excludes:

- Non-aggregate or non-value-initializable argument structures, inheritance,
  unions, and reference/cv-qualified/bit-field/C-array members.
- Nested wrappers, structural containers other than `vector`, built-in character
  pointer receivers, and an `ignore` annotation.
- Named `vector<bool>`, constants appended to collections, and optional,
  positional, nonintegral, Boolean, or character counters.
- Required positions after optional positions, multiple ordinary positional
  collections, and optional/defaulted singles after an ordinary positional vector.
- Optional single prefixes when a positional vector has a required suffix,
  or additional positions after a subcommand selector or raw remainder.
- Optional textual values for flags, multi-token named occurrences, and separate
  raw forwarding triggered by `--`.
- Automatic cross-field dependencies or mutual-exclusion checks.

See the API doc comments in [parse.h](include/clap/parse.h),
[annotations.h](include/clap/annotations.h), [scanner.h](include/clap/scanner.h),
[settings.h](include/clap/settings.h), and the other public API declarations for
behavior and declaration restrictions, and [todo.md](todo.md) for remaining work
and decisions. In particular, the proposed
`converter<T>`, `convert_with`, and `validate` interfaces are **not approved API**.

## Usage

Eight buildable examples progress from basic fields to Git/Docker command
subsets. See [examples/README.md](examples/README.md) for build instructions and
an overview of each example. Enable them with `-DCLAP_BUILD_EXAMPLES=ON`.

Each standalone example below uses its own argument schema and the default
settings unless stated otherwise. Later fragments omit common includes and
`main`. Commands use `app` as the executable; static help uses the declared or
inferred command name, not runtime `argv[0]`.

### Parse and handle the result

```cpp
#include <clap/clap.h>

#include <iostream>
#include <string>
#include <utility>
#include <variant>

struct [[=clap::command_name("app"),
         =clap::description("Process an input file.")]] Args {
    [[=clap::description("Input file."),
      =clap::value_name("FILE")]]
    std::string input;

    [[=clap::short_arg('o'), =clap::long_arg,
      =clap::long_arg("out"),
      =clap::description("Output file."),
      =clap::value_name("PATH")]]
    std::string output = "result.txt";
};

int main(int argc, char** argv) {
    auto result = clap::parse<Args>(argc, argv);

    if (!result) {
        std::cerr << result.error().to_string() << '\n';
        return 2;
    }
    if (auto* help = std::get_if<clap::help_request>(&*result)) {
        std::cout << help->text;
        return 0;
    }
    if (auto* version = std::get_if<clap::version_request>(&*result)) {
        std::cout << version->text << '\n';
        return 0;
    }

    Args args = std::get<Args>(std::move(*result));
    std::cout << args.input << " -> " << args.output << '\n';
    return 0;
}
```

The result type is:

```cpp
clap::parse_result<Args>
// std::expected<
//     std::variant<Args, clap::help_request, clap::version_request>,
//     clap::parse_error>
```

Help and version are control outcomes, not errors or incomplete `Args`. The
application chooses streams and exit codes; version handling remains a valid
branch even when version reporting is disabled by default.

| Invocation | Outcome |
| --- | --- |
| `app source.txt` | `input="source.txt"`, `output="result.txt"` |
| `app source.txt -o report.txt` | `output="report.txt"` |
| `app --out=a=b source.txt` | `output="a=b"` |
| `app source.txt -o=file` | `output="=file"`; short forms do not strip `=` |
| `app source.txt -o ""` | `output=""` |
| `app source.txt --output --help` | `output="--help"`; no help request |
| `app source.txt --output` | Missing-value error |
| `app -- --help` | `input="--help"`, `output="result.txt"`; no help request |
| `app` | Missing-required-input error |
| `app --help` | Static root help |
| `app source.txt --outp file` | Unknown option, not an abbreviation |

### Required, defaulted, and optional named values

```cpp
struct Args {
    [[=clap::long_arg]] unsigned jobs;
    [[=clap::long_arg]] int retries = 3;
    [[=clap::long_arg]] std::optional<int> limit;
    [[=clap::long_arg]] std::optional<int> timeout = 10;
};
```

| Invocation | `jobs` | `retries` | `limit` | `timeout` |
| --- | --- | --- | --- | --- |
| `app --jobs 2` | 2 | 3 | `nullopt` | 10 |
| `app --jobs 2 --limit -10` | 2 | 3 | -10 | 10 |
| `app --jobs=2 --retries 1 --limit 0 --timeout 20` | 2 | 1 | 0 | 20 |

`app` fails because `jobs` is required, despite its C++ value-initialized zero.
`--jobs -1`, `--retries ""`, and `--limit 1e3` fail conversion. In
`--limit --help`, `"--help"` is the required value and fails as an integer,
rather than requesting help.

No field silently receives a type's empty value as a substitute for a required
argument. `optional` or an explicit initializer changes that absence rule.

### Scalar repetition and field overrides

```cpp
constexpr clap::settings strict{
    .on_repeat = clap::repeat_policy::error,
};

struct Args {
    [[=clap::short_arg('j'), =clap::long_arg,
      =clap::on_repeat(clap::repeat_policy::last_wins)]]
    unsigned jobs = 4;

    [[=clap::long_arg]]
    std::string output = "result.txt";

    [[=clap::long_arg]]
    std::vector<std::string> include;

    [[=clap::short_arg('v'), =clap::count]]
    unsigned verbosity;
};

auto result = clap::parse<Args, strict>(argc, argv);
```

| Invocation | Outcome |
| --- | --- |
| `app -j 2 --jobs 8` | `jobs=8`; aliases share the field override |
| `app --output a --output b` | Repeated-argument error |
| `app --include a --include b -vv` | `include={"a","b"}`, `verbosity=2` |

Without `strict`, ordinary named values and flags default to last assignment.
Collections and counters have their own accumulation semantics; global repeat
rejection does not disable them. Explicit `on_repeat` on them or on positionals
is a declaration error.

### Short groups

```cpp
struct Args {
    [[=clap::short_arg('v'), =clap::count]] unsigned verbosity;
    [[=clap::short_arg('q')]] bool quiet;
    [[=clap::short_arg('o')]] std::string output = "result.txt";
};
```

| Invocation | `verbosity` | `quiet` | `output` |
| --- | --- | --- | --- |
| `app -vqo file` | 1 | true | `"file"` |
| `app -vqofile` | 1 | true | `"file"` |
| `app -o-vq` | 0 | false | `"-vq"` |
| `app -vo --` | 1 | false | `"--"` |

A value-taking member ends the group: its remaining suffix is a value, never
more options. Without a suffix, it consumes the next token unconditionally.
`app -q=false` is invalid because `=` is not another short name.

### Boolean flags and inverse names

```cpp
struct Args {
    [[=clap::short_arg('c'), =clap::long_arg,
      =clap::negative_names(true)]]
    bool color;

    [[=clap::long_arg, =clap::negative_names(true)]]
    bool cache = true;

    [[=clap::long_arg,
      =clap::long_arg("disable-progress", false),
      =clap::short_arg('P', false),
      =clap::negative_names(false)]]
    std::optional<bool> progress;

    [[=clap::long_arg, =clap::negative_names(true)]]
    std::optional<bool> tracing = true;
};
```

| Invocation | `color` | `cache` | `progress` | `tracing` |
| --- | --- | --- | --- | --- |
| `app` | false | true | `nullopt` | true |
| `app -c --no-cache --progress --no-tracing` | true | false | true | false |
| `app --disable-progress` | false | true | false | true |
| `app --progress -P --color --no-color` | false | true | false | true |

Flags assign constants; they never toggle or consume the next token.
`--cache` keeps true rather than switching it off. `--color=false` is an
unexpected-value error. With this schema, `--progress false` sets the flag and
then fails on the unclaimed positional token `false`.

Generation is off by default. Enabling it creates `no-` names for all positive
long aliases, not short aliases. `negative_names(false)` preserves the explicit
`--disable-progress`/`-P` names even if global generation is enabled, while
preventing an automatic `--no-progress`.

### Counters and constant assignments

```cpp
#include <limits>

struct Args {
    [[=clap::short_arg('v'), =clap::long_arg("verbose"),
      =clap::count,
      =clap::long_arg("quiet", 0),
      =clap::long_arg("debug", 3),
      =clap::long_arg("max-verbosity",
                     std::numeric_limits<unsigned>::max())]]
    unsigned verbosity = 3;
};
```

| Invocation | `verbosity` |
| --- | --- |
| `app` | 0 |
| `app -vv --verbose` | 3 |
| `app -v --debug -v` | 4 |
| `app --debug --quiet` | 0 |
| `app --quiet -v` | 1 |

The initializer executes, but its value is reset before parsing. Constant
assignments and increments execute in input order. `--max-verbosity -v` is an
overflow error, not wraparound. `--verbose=3` is invalid: the counter name
does not take a value.

Signed integral counters behave similarly within their ranges. `bool`, character
types (including signed/unsigned `char`), enums, floating types, `optional`, and
collections are not counters. This also excludes an 8-bit typedef if its
underlying type is signed/unsigned `char`.

### Enums and constant-only selectors

```cpp
enum class Format {
    Text,
    Json [[=clap::enum_name,
           =clap::enum_name("application/json"),
           =clap::description("JSON output.")]],
    Yaml
};

struct Args {
    [[=clap::long_arg, =clap::value_name("FORMAT"),
      =clap::long_arg("json", Format::Json),
      =clap::long_arg("yaml", Format::Yaml)]]
    Format format = Format::Text;

    [[=clap::long_arg("fast", 3), =clap::long_arg("slow", 1)]]
    unsigned speed;
};
```

| Invocation | Outcome |
| --- | --- |
| `app --fast` | `speed=3`, `format=Text` |
| `app --slow --format application/json` | `speed=1`, `format=Json` |
| `app --fast --yaml --json` | `speed=3`, `format=Json` |
| `app --fast --format yaml` | `speed=3`, `format=Yaml` |
| `app --fast --format json` | `speed=3`, `format=Json` |
| `app --fast --format Yaml` | Invalid value: the inferred name is `yaml` |
| `app --json` | Missing required `speed` |

`speed` is required even though its names take no values: at least one must set
the field. No cross-field alternative-group feature is involved.

An unannotated enumerator uses its identifier in kebab-case, like an implicit
long name: `VeryVerbose` becomes `very-verbose`. Explicit `enum_name` annotations
replace the inferred name; a bare `enum_name` includes it as an alias. Enum
constants in `long_arg` are C++ values, independent of these text aliases.

Constant compatibility is checked at compile time and follows C++ copy-initialization:
a constant is accepted when `T value = constant;` is valid, equivalently when
`std::convertible_to<decltype(constant), T>` is satisfied. Ordinary implicit
conversions therefore apply, including narrowing numeric conversions; this is not
an exact-value check. Enums require their own enum type because integers do not
implicitly convert to enums, and `"Json"` is not converted to `Format::Json`
inside an annotation. Boolean targets follow the same rule, so an integer constant
can initialize a `bool` when copy-initialization permits it.

### Numeric, character, and positional Boolean values

```cpp
#include <cstdint>

struct Args {
    int offset;
    double scale;
    bool enabled;
    char delimiter;
    std::uint8_t level;
};
```

| Invocation | Values |
| --- | --- |
| `app -10 1e3 TRUE ";" 255` | `-10`, `1000.0`, true, `';'`, 255 |
| `app 010 .5 f , 0` | `10`, `0.5`, false, `','`, 0 |

Here `uint8_t`, when available, is an 8-bit unsigned numeric value, not a
single-character receiver. `char` instead takes exactly one byte.

Examples of errors:

- `app -1e3 1 true , 0`: the first token is positional, but not an integer.
- `app 0 1 yes , 0`: Boolean text must be `0`, `1`, `true`, `false`, `t`, or `f`,
  case-insensitively.
- `app 0 1 true ab 0`: more than one byte for `char`.
- `app 0 1 true , 256`: outside `uint8_t`'s range.
- `app 0 0x10 true , 0`: hexadecimal is not a built-in numeric format.

Values must be consumed completely, without trimming or locale dependence.
Leading zeroes are decimal. Unsigned receivers accept leading `+` and reject negative signs, including
`-0`. UTF-8 multibyte characters do not fit `char`; use a string for such text.

### Custom value scanners

Explicitly specialize `clap::scanner<T>` to convert one complete token. There is
no automatic constructor or stream-extraction fallback:

```cpp
#include <clap/clap.h>

#include <expected>
#include <string_view>

struct octet {
    unsigned value;
};

template <>
struct clap::scanner<octet> {
    static std::expected<octet, clap::scan_error>
    scan(std::string_view text) noexcept {
        auto value = clap::scanner<unsigned>::scan(text);
        if (!value) {
            return std::unexpected(value.error());
        }
        if (*value > 255) {
            return std::unexpected(clap::scan_error{
                clap::scan_error::invalid_scanned_value, "Octet exceeds 255"});
        }
        return octet{.value = *value};
    }
};

struct Args {
    [[=clap::long_arg]] octet level;
};
```

`app --level 256` returns `parse_errc::invalid_value` with the custom scan error
in `cause`; `to_string()` returns `"Octet exceeds 255: level"`.
Ordinary input failures use `std::expected`, not exceptions. `std::string` scanning may
allocate; ordinary allocation exceptions still propagate.

`scan_error` has `constexpr noexcept` constructors taking a code alone, using a
default static message, or a code and a custom null-terminated `const char*`,
with `code()` and `msg()` accessors. The custom-message overload borrows the
message without allocating or copying. The caller must keep its storage valid
while the error or its diagnostic views are used; static lifetime is not required.
The example uses a string literal for convenience.

Custom string types use the same explicit `scanner<T>` customization. Construct
the result from the supplied view or its pointer and length; the input is not
necessarily null-terminated. The scanner determines whether the custom string
owns or borrows its text.

`optional<T>` and `vector<T>` remain structural wrappers; a custom range is a
scalar, not an inferred collection. An explicit scanner may return a borrowing
type if the user manages its lifetime. Constants and counters do not pass through
scanners. Raw remainders scan each whole token without delimiter splitting.

### Borrowed strings

`std::string_view`, `optional<std::string_view>`, and `vector<std::string_view>`
borrow input bytes rather than copying them. Empty values are accepted, and
ordinary collection elements can be views of delimiter-separated pieces within a
token. Remainder elements borrow whole tokens. These views are not necessarily
null-terminated.

Keep the token strings alive and unchanged while using the parsed views,
including copies or moves of the result. The `argv` pointer array itself need
not remain alive. String views assigned by constant aliases refer to static
storage instead. `std::string` continues to own its text.

### Filesystem paths

`std::filesystem::path` is a built-in scalar receiver, also supported inside
`optional` and `vector`. It owns its value and accepts empty input. Conversion
follows `std::filesystem::path(text)`, using native narrow-character encoding and
`auto_format`. Parsing does not check existence, normalize paths, or expand `~`.
Allocation and encoding-conversion exceptions propagate.

Ordinary path collections use the usual delimiter splitting; use
`[[=clap::no_delim]]` to preserve commas in each path. Remainders always preserve
whole tokens.

### Named and positional collections

```cpp
struct Args {
    [[=clap::short_arg('I'),
      =clap::long_arg("include"), =clap::long_arg("inc")]]
    std::vector<std::string> include = {"system"};

    [[=clap::long_arg]]
    std::vector<int> number;

    std::vector<std::string> files;
};
```

| Invocation | `include` | `number` | `files` |
| --- | --- | --- | --- |
| `app` | `{"system"}` | `{}` | `{}` |
| `app a.cpp -Iuser b.cpp --inc local --number -1 --number 2` | `{"user","local"}` | `{-1,2}` | `{"a.cpp","b.cpp"}` |
| `app --include first second` | `{"first"}` | `{}` | `{"second"}` |
| `app --include ""` | `{""}` | `{}` | `{}` |
| `app --include a,b -Ic --inc a,d --number 1,2 --number 3 x.cpp,y.cpp` | `{"a","b","c","a","d"}` | `{1,2,3}` | `{"x.cpp","y.cpp"}` |
| `app --include ",a,,"` | `{"","a","",""}` | `{}` | `{}` |

Each named occurrence consumes one value token, then splits it; ordinary
positional collection tokens split the same way. Pieces and repeated occurrences
append in command-line order, preserving duplicates. The first supplied element
replaces initializer defaults.

`settings::delimiter` defaults to `","`. It is an exact string separator, so
multi-character delimiters such as `"::"` are supported. Set `.delimiter = ";"`
in `clap::settings` to change it globally, or `.delimiter = clap::no_delim`
(equivalently `.delimiter = ""`) to disable splitting.

A field annotation such as `[[=clap::delimiter(";")]]` overrides the setting,
including re-enabling splitting when globally disabled. For example, an annotated
named vector accepts `--include 'a;b' --include c` as `{"a","b","c"}`.
`[[=clap::no_delim]]` is shorthand for `[[=clap::delimiter(clap::no_delim)]]`;
both it and `[[=clap::delimiter("")]]` disable splitting for that field. Delimiter
annotations apply only to ordinary named or positional `std::vector<T>` fields;
they are invalid on scalars, optionals, and raw remainder fields. Only one
delimiter annotation is allowed per field: repeating `no_delim` or mixing it
with another delimiter annotation is a duplicate annotation error.

Empty pieces are preserved, including leading and trailing pieces; an empty
token produces one empty piece. Each piece is scanned separately, and the element
scanner decides its validity. Parsing stops at the first scan error, retaining
the original token index and existing field/alias context. Invalid numeric
elements fail immediately rather than falling back to `files`.

There is no trimming, CSV quoting, or escape processing. Shell quotes do not
disable splitting: `--include "a,b"` still supplies two elements. Raw remainder
capture passes each whole token unchanged to its element scanner.

Ordinary positional collections use the same default replacement:

```cpp
struct Args {
    std::vector<std::string> files = {"default.txt"};
};
```

`app` preserves `{"default.txt"}`; `app a b` returns `{"a","b"}`.
`app -` returns `{"-"}` without interpreting stdin. `app -- -file --` returns
`{"-file","--"}`: the first separator is removed, the second is literal.

A positional Boolean collection is also valid:

```cpp
struct Args {
    std::vector<bool> states;
};
```

`app t 0 TRUE` yields `{true,false,true}`; `app` yields `{}`. Adding a named
annotation to this `vector<bool>` is invalid.

### Optional positions and greedy allocation

```cpp
struct Args {
    std::string input;
    int retries = 3;
    std::optional<std::string> label;
    std::vector<int> numbers;
};
```

| Invocation | `input` | `retries` | `label` | `numbers` |
| --- | --- | --- | --- | --- |
| `app file` | `"file"` | 3 | `nullopt` | `{}` |
| `app file 2` | `"file"` | 2 | `nullopt` | `{}` |
| `app file 2 batch 10 -5` | `"file"` | 2 | `"batch"` | `{10,-5}` |
| `app file 2 7` | `"file"` | 2 | `"7"` | `{}` |

`app file batch` fails conversion of `retries`. The parser does not skip that
position to try `label`. To set positions independently, expose them as names.
Required singles precede optional singles; one ordinary variadic collection
may appear last. Alternatively, a vector may have a required single suffix as
described below.

Optional positions can also have defaults:

```cpp
struct Args {
    std::optional<int> first;
    std::optional<std::string> second = "default";
};
```

`app` returns `nullopt` and `"default"`; `app 5` returns 5 and `"default"`;
`app 5 name` returns 5 and `"name"`. There is no syntax to skip `first` alone.

### Positional collections with a required suffix

```cpp
struct Args {
    std::vector<std::string> sources;
    std::string destination;
};
```

| Invocation | `sources` | `destination` / outcome |
| --- | --- | --- |
| `app a b out` | `{"a","b"}` | `"out"` |
| `app out` | `{}` | `"out"` |
| `app` | `{}` | missing destination |
| `app a,b out` | `{"a","b"}` | `"out"` |
| `app a,b` | `{"a","b"}` | missing destination |
| `app a b,c out` | `{"a","b","c"}` | `"out"` |
| `app a b,c` | `{"a","b","c"}` | missing destination |

The layout is `required singles... -> ordinary vector -> required singles...`.
The prefix may be empty; the suffix may contain several different supported
scalar types. Named fields may be interleaved in the declaration without
affecting positional order. Optional/defaulted singles on either side are
invalid in this layout, as are a second positional vector or a trailing selector
or remainder. A vector at the end still allows its existing optional prefixes.
By default, the vector permits zero supplied elements and retains its initializer
until a vector element is supplied.

The final positional tokens fill suffix fields left to right, one token per
field. Short input is not right-aligned: with `values... first second`, input
`a b c d` gives values `{"a","b"}`, first `"c"`, second `"d"`; input `a`
fills first and reports missing second.

A token containing the vector's enabled, nonempty effective delimiter belongs
entirely to the vector, along with preceding tokens in the vector/suffix region.
Only tokens after the last delimiter-bearing token can fill suffix fields.
Field overrides and exact multi-character delimiters apply.
With splitting disabled, inactive delimiter text has no special routing role.
This rule applies only within the vector/suffix region, not to required prefixes
or named option values; existing empty-piece, whitespace, and quoting rules remain.

In this layout, an option error or help/version request may take precedence
over an invalid positional value earlier in the input.

Use `[[=clap::min_items(n)]]` on an ordinary positional vector to require at least
`n` supplied elements (zero by default). With `min_items(1)` on `sources`, no
operands diagnoses missing sources and one operand diagnoses missing destination.
Delimiter-split elements count individually, so `min_items(2)` accepts `a,b out`;
initializer elements do not count.

### Commands, aliases, and local option scopes

```cpp
struct [[=clap::command_name("add"),
         =clap::command_name("a"),
         =clap::description("Add files.")]] Add {
    [[=clap::long_arg]] bool force;
    std::vector<std::string> files;
};

struct [[=clap::command_name,
         =clap::command_name("ls")]] List {
    [[=clap::short_arg('a'), =clap::long_arg]] bool all;
};

struct [[=clap::command_name("app")]] Args {
    [[=clap::long_arg]] bool verbose;

    [[=clap::subcommand, =clap::value_name("COMMAND")]]
    std::variant<Add, List> command;
};
```

| Invocation | Outcome |
| --- | --- |
| `app --verbose add a.txt b.txt` | Root `verbose=true`; `Add{force=false, files={"a.txt","b.txt"}}` |
| `app a --force file` | Select `Add` through alias `a`; `force=true` |
| `app list -a` | Select `List`; `all=true` |
| `app ls --help` | Static help with canonical name `app list` |
| `app add list` | `Add::files={"list"}`, not a second command |
| `app add --verbose file` | Unknown child option; no parent fallback |
| `app unknown` | Unknown-command error |
| `app -- add` | Error: the separator disables command recognition |
| `app` | Missing-command error, despite the initial C++ variant value |

Command names use the long-option alphabet: ASCII letters, digits, `-`, `_`, `.`,
starting with a letter or digit. The first declared name is canonical; the rest
are aliases. Explicit names replace inference, unless a bare `command_name`
includes the type-derived kebab-case name. Descriptions and names belong on type
definitions.

To permit no command, replace the selector above with:

```cpp
[[=clap::subcommand]]
std::variant<std::monostate, Add, List> command;
```

Then `app` returns `monostate`; `app add` selects `Add` with an empty file list.
An explicit initializer on the selector is forbidden. Defaults belong in each
command's fields, not in a preselected variant.

Parent and child may each declare `verbose`: in
`app --verbose add --verbose`, the two spellings would address separate fields.
Sibling commands also have independent namespaces.

### Required prefixes and nested commands

Using `Add` and `List` from above:

```cpp
struct [[=clap::command_name("app")]] Args {
    std::string repository;

    [[=clap::subcommand]]
    std::variant<Add, List> command;
};
```

`app repo add file` uses repository `"repo"` and selects `Add`.
`app add list` uses repository `"add"` and selects `List`. Required positions
are filled before the selector; names are not searched for out of position.
Optional or variadic parent positions before the selector are invalid.

Nested selection uses the same annotation:

```cpp
struct [[=clap::command_name("add")]] AddRemote {
    std::string name;
    std::string url;
};

struct Remote {
    [[=clap::subcommand]]
    std::variant<AddRemote> command;
};

struct [[=clap::command_name("app")]] Args {
    [[=clap::subcommand]]
    std::variant<Remote, List> command;
};
```

`app remote add origin https://example.org/repo` selects `Remote` and then
`AddRemote{name="origin", url="https://example.org/repo"}`.
`app remote` fails because the nested command is still required.

### Raw tails

`[[=clap::remainder]]` accepts `std::vector<T>` for every otherwise-supported
scalar `T` with a valid `clap::scanner<T>`. This includes built-in numbers,
Booleans, enums, `std::string`, borrowed `std::string_view`, and custom types,
including custom strings with explicit scanners.

Once capture starts, each remaining whole token is passed unchanged to
`scanner<T>` exactly once, appending converted elements in input order. The
global delimiter is ignored, and delimiter annotations on remainders are
invalid. `std::string` elements own their bytes; `std::string_view` elements
borrow the caller's token storage. Custom scanners determine whether their
results own or borrow text, following the same lifetime rules as other fields.

```cpp
struct Run {
    [[=clap::long_arg]]
    std::string name = "";

    std::string image;

    [[=clap::remainder, =clap::value_name("ARG")]]
    std::vector<std::string> command = {"--default"};
};

struct [[=clap::command_name("app")]] Args {
    [[=clap::subcommand]]
    std::variant<Run> command;
};
```

| Invocation | `Run::name` | `Run::image` | `Run::command` |
| --- | --- | --- | --- |
| `app run --name demo ubuntu echo --help` | `"demo"` | `"ubuntu"` | `{"echo","--help"}` |
| `app run ubuntu --name other` | `""` | `"ubuntu"` | `{"--name","other"}` |
| `app run ubuntu -- echo` | `""` | `"ubuntu"` | `{"--","echo"}` |
| `app run -- ubuntu echo --help` | `""` | `"ubuntu"` | `{"echo","--help"}` |
| `app run --name -- ubuntu echo` | `"--"` | `"ubuntu"` | `{"echo"}` |
| `app run ubuntu` | `""` | `"ubuntu"` | `{}` |

Capture starts immediately after `image`, even if the next token is a known
option. Initializer elements are eagerly discarded after C++ initialization,
before any tokens are read, even when no remainder tokens are supplied. In raw
mode, option, help, version, and command spellings, `=`, and `--` are data for the
scanner. Before capture, normal required-value and separator rules still apply.

Scanners can reject any captured token. For example, a `std::vector<int>`
remainder accepts `1 -2`, but rejects `1,2` or `--help` as an invalid integer.
Conversion stops at the first failure with `parse_errc::invalid_value`, the
original input index, field context, and scanner error in `cause`. Ordinary
scanner exceptions propagate.

A standalone forwarding schema can have no prefix:

```cpp
struct Args {
    [[=clap::remainder]]
    std::vector<std::string> arguments;
};

constexpr clap::settings forwarding{
    .help = false,
};

auto result = clap::parse<Args, forwarding>(argc, argv);
```

`app --help -x` returns `{"--help","-x"}`; `app -- --help` returns
`{"--","--help"}`. Disabling help here is optional: immediately active capture
makes enabled help/version names unreachable, which is permitted. They remain
literal tokens rather than terminal requests.

Each command may have one remainder, which must be its last positional field.
Do not put named fields in such an immediately raw schema, or an ordinary
positional collection or subcommand selector before a raw tail. There is no initial
`after_separator` marker: `--` does not switch to another receiving field.

### Help, version, and global settings

```cpp
constexpr clap::settings options{
    .on_repeat = clap::repeat_policy::error,
    .negative_names = true,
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

auto result = clap::parse<Args, options>(argc, argv);
```

Global settings apply to the tree; applicable field annotations override them.
There is no initial command-level settings layer. Name lists replace defaults,
use explicit `short_arg`/`long_arg` entries, and require no `clap::names` wrapper.
They cannot contain constant actions or collide with user-declared names.

With the command schema above in **Commands, aliases, and local option scopes**:

| Invocation | Outcome |
| --- | --- |
| `app --usage` | Root help |
| `app help` | Same root help; `help_names` changes only option spellings |
| `app help ls` | `List` help using its canonical path |
| `app list --usage` | `List` help |
| `app --help` | Unknown option: the standard name was replaced |
| `app -V` | Version text `"app 1.2.3"` |
| `app --version add` | Version; do not process `add` |
| `app list --version` | Unknown option: built-in version is root-only |

Default help is enabled with `-h` and `--help` in each command. Commands with
children also get a `help` subcommand, recursively, returning the same help text
for the current command when called without arguments. `help [COMMAND...]` follows
a path of child command aliases and returns the final command's help without
constructing commands along the path or requiring their arguments. This works
at any nesting level: `app help list ref` and `app list help ref` return the same
help as `app list ref --help`. Unknown aliases among a target's children are
unknown-command errors; any token after reaching a command without children is
an unexpected-argument error. Options and separators
are not interpreted after `help`; `help --help` and `help help` are currently
unknown-command errors. Its name is reserved among that selector's command
names and aliases. Set `.help=false` to disable both forms and release their
names. The subcommand is recognized only at the selector's position, after any
preceding positional arguments. Version is disabled until `.version` supplies
text; its default name when enabled is only `--version`.

Help text is compiled into static storage and returned as
`help_request::text`; no `format_help` call is needed. The root name is inferred
from its type or supplied by `command_name`, never taken from `argv[0]`.
`description` supplies text; `value_name` supplies only a placeholder.
Without a label, `outputFile` becomes `OUTPUT_FILE`.

`version_request::text` is also a `std::string_view` into static storage.
Both help and version text remain valid after the input is destroyed.

Placeholders appear only on consuming spellings (`--format FORMAT`, not
`--json`); they may also label positions, collections, selectors, and raw tails.
Labels on flags, counters, or other wholly zero-value fields are invalid.
Runtime width changes and automatic display of computed defaults are not part
of the initial help API.

A help/version request is recognized in normal parse order, not by a prescan.
Earlier encountered errors remain errors; help/version options ignore later tokens, while
the help subcommand consumes its optional command path as described above. A preceding option
requiring a value, an ordinary `--`, or active raw capture prevents interpreting
that token as help/version.

### Programmatic input and diagnostics

```cpp
struct Args {
    [[=clap::long_arg]]
    unsigned threads;

    [[=clap::long_arg,
      =clap::on_repeat(clap::repeat_policy::error)]]
    std::string output = "result.txt";

    [[=clap::long_arg]]
    bool color;
};
```

`parse` takes `argc` and `argv`, skipping the executable token at `argv[0]`:

```cpp
const char *argv[] = {"app", "--threads", "bad"};
auto result = clap::parse<Args>(3, argv);
// result.error().code == clap::parse_errc::invalid_value
// result.error().argument_index == 2
// result.error().cause.has_value()
```

There is no overload that splits a single command string. Input is
read-only. Parsed `std::string` values own their contents; `std::string_view`
values borrow input as described above. An error's `context`
may borrow an input token: keep the token strings alive and unchanged while
using that context, including when calling `to_string()`. The pointer array
itself need not remain alive.

For the schema above, errors from full `argv` use its original indices:

| Invocation | `parse_errc` | `argument_index` |
| --- | --- | --- |
| `app --unknown` | `unknown_option` | 1 |
| `app --threads bad` | `invalid_value` | 2 |
| `app --threads=bad` | `invalid_value` | 1 |
| `app --threads` | `missing_value` | 1 |
| `app --color=false` | `unexpected_value` | 1 |
| `app --threads 1 --output a --output b` | `repeated_argument` | 5 |
| `app --threads 1 extra` | `unexpected_argument` | 3 |
| `app` | `missing_required_argument` | `nullopt` |

Use `code` and `argument_index` for structured handling. Scan failures retain a
`scan_error` in `cause` and use its borrowed `msg()` as `reason`; non-scan errors
have `cause == nullopt` and static reason text. `context` is a view of static
schema text or the offending input token. Error construction does not allocate.
`error.to_string()` produces the owned diagnostic `"reason: context"` and may
allocate and throw. Parsing stops at the first error, without a partial `Args`.

Built-in malformed values retain `"Invalid value"` messages, except for the
specific `char` width diagnostic. Empty nonstring/nonenum scans report
`end_of_input`; numeric range causes distinguish positive/negative overflow and
underflow, with `std::from_chars` retaining floating-point conversion authority.

### Initialization and exceptions

Every command type is a public-field aggregate supporting `Args{}` and move
construction; whole-structure copying/assignment is not required. Methods,
static members, and nested types are not arguments.

```cpp
struct Args {
    [[=clap::long_arg]] unsigned threads = 4;
    [[=clap::long_arg]] unsigned queue = threads * 2;
};
```

`app --threads 8` returns `threads=8`, `queue=8`, not sixteen:
`Args{}` runs before parsing, then CLI assignments update fields without
recalculating dependent defaults.

Initializers execute even for overridden fields, help, version, or erroneous
input. Counter/raw-tail values are reset after C++ initialization, so ignoring
their values does not suppress initializer side effects.

Instantiating `parse` requires valid declarations for the root and every
selectable child, including when inspecting its exception specification.
Construction of the immutable command schema exclusively owns these compile-time
checks. Parsing, help generation, and exception analysis query its persistent
records; scanner conversion remains separate.

`parse` is conditionally `noexcept`. Its exception analysis uses
`nothrow_parseable` as an implementation detail, not a supported public
customization API. The analysis consumes the valid schema and checks runtime
parsing operations: initialization and destruction, result transfer,
`noexcept(scanner<T>::scan(...))`, assignment, collection operations and every
selectable child. It does not duplicate declaration checks.

```cpp
struct Count {
    [[=clap::long_arg]] int count = 0;
};
static_assert(noexcept(clap::parse<Count>(0, nullptr)));
```

Nonallocating scalar and optional receivers, including `std::string_view`, can
permit nonthrowing parsing; `std::string`, vectors and raw tails cannot.
A throwing initializer also prevents `noexcept`,
even for a primitive field or an unselected child command. For potentially
throwing schemas, exceptions propagate rather than being relabeled as CLI
errors. An initializer can throw before `--help` is read. Error formatting with
`to_string()` is outside this guarantee.

Duplicate names, repeated singleton annotations, unsupported member types,
incompatible constants, and annotations on inapplicable fields are compile-time
schema errors, not `parse_error` outcomes. CLI repetition policies do not choose
between conflicting declarations. See the complete restrictions and remaining
work in [todo.md](todo.md).
