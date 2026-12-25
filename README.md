# clap

A C++26 reflection-based command-line argument library with a header-based public
API and no runtime dependencies. Development and builds use Nix; see
[BUILD.md](BUILD.md).

The [documentation build](BUILD.md#building-the-documentation) uses Doxygen
with the [Doxygen Awesome](https://github.com/jothepro/doxygen-awesome-css) sidebar-only theme.

`<clap/clap.h>` is the umbrella header. Separate headers provide annotations
(`<clap/annotations.h>`), settings (`<clap/settings.h>`), parsing
(`<clap/parse.h>`), parse errors (`<clap/parse_error.h>`), help formatting
(`<clap/help.h>`), scanner customization (`<clap/scanner.h>`), and scan errors
(`<clap/scan_error.h>`).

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
- Return arguments, static help, or structured errors without printing, exiting,
  or modifying the input.
- Customize help text blocks, fields, sections, or the complete formatter using
  the parser's resolved metadata.

If an option requires a value and none is attached, it consumes the next token,
even `--help` or `--`. Use `-- -1.25` to pass `-1.25` as a positional argument
instead of a short option group.
Unknown names are errors. Long-name abbreviations are not inferred.

Restrictions:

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
and decisions.

## Usage

See [examples/README.md](examples/README.md) for buildable examples.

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

    Args args = std::get<Args>(std::move(*result));
    std::cout << args.input << " -> " << args.output << '\n';
    return 0;
}
```

`clap::parse<Args, Settings, Help>(argc, argv)` returns:

```cpp
clap::parse_result<Args, Settings>
// std::expected<
//     std::variant<Args, clap::help_request>,
//     clap::parse_error<Args, Settings>>
```

`Settings` defaults to `clap::settings{}` for `parse`, `parse_result`, and
`parse_error`. Changing only the `Help` formatter leaves both types unchanged.
Returning help ends parsing. The application chooses streams and exit codes.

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

### Reuse nested argument aggregates

```cpp
struct network_args {
    [[=clap::long_arg]] std::string host;
    [[=clap::long_arg]] int timeout = 30;
};
struct Args {
    [[=clap::flatten]] network_args network;
};
```

`app --host example.org --timeout 10` fills `args.network.host` and
`args.network.timeout` in the returned `Args`. Add `flatten` at every aggregate
boundary to expand recursively. Named fields, positionals, and selectors behave
as if declared in place of the wrapper, sharing the enclosing command's names
and layout. Initialization still follows nested C++ storage; a wrapper initializer
does not make a required leaf optional.

Add a scoped help category to a bundle without changing its storage or parsing:

```cpp
struct Args {
    [[=clap::flatten, =clap::help_heading("Connection:")]]
    network_args network;
};
```

Leaves inherit this heading recursively. A nested flattened field or individual
argument can override it with its own `help_heading`, including `""`. Overrides
do not leak to siblings or selected child commands. A heading on the aggregate
type itself is command metadata, not an argument default.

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

Short aliases are single case-sensitive ASCII letters, digits or punctuation (`0x21`–`0x7E`), excluding `-`.
Non-alphanumeric aliases must be explicit.

```cpp
struct Args {
    [[=clap::short_arg('v'), =clap::short_arg('1'), =clap::count]] unsigned verbosity;
    [[=clap::short_arg('q'), =clap::short_arg('2')]] bool quiet;
    [[=clap::short_arg('o')]] std::string output = "result.txt";
};
```

| Invocation | `verbosity` | `quiet` | `output` |
| --- | --- | --- | --- |
| `app -vqo file` | 1 | true | `"file"` |
| `app -vqofile` | 1 | true | `"file"` |
| `app -o-vq` | 0 | false | `"-vq"` |
| `app -vo --` | 1 | false | `"--"` |
| `app -12` | 1 | true | `"result.txt"` |
| `app -1qo file` | 1 | true | `"file"` |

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

Flags reject attached values. Enable `negative_names` globally or per field to
give each long flag that assigns `true` a `--no-` alias that assigns `false`.
On `bool` and `std::optional<bool>`, this includes constants that implicitly
convert to `true` at compile time: `long_arg("simulate", 2)` generates
`--no-simulate`. Zero, `false`, runtime-only conversions and short names
generate no inverse.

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

Counters start at zero after member initialization. Actions execute in input
order; overflow is an error.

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

`speed` is required even though its names take no values.

An unannotated enumerator uses its identifier in kebab-case, like an implicit
long name: `VeryVerbose` becomes `very-verbose`. Explicit `enum_name` annotations
replace the inferred name; a bare `enum_name` includes it as an alias. Enum
constants in `long_arg` are C++ values, independent of these text aliases.

`[[=clap::enum_flags]] Format format;` generates `--text`, `--json`, and
`--yaml` using each enumerator's first alias, which must be a valid long name.
Add `=clap::long_arg` to also accept `--format VALUE`.

Alias constants must be implicitly convertible to the field's value type.
For example, `clap::long_arg("stdout", "-")` can assign a `std::filesystem::path`,
but a `std::string_view` constant cannot implicitly construct a `std::string`.
Character array constants must end in a null byte. As in ordinary C++, `"x\0y"`
converts to `"x"` for `std::string`, `std::string_view` and `std::filesystem::path`.
To keep all three bytes, use `std::string{"x\0y", 3}` for an owned string or
`std::string_view{"x\0y", 3}` for a view.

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
| `app -- -10 1e3 TRUE ";" 255` | `-10`, `1000.0`, true, `';'`, 255 |
| `app 010 .5 f , 0` | `10`, `0.5`, false, `','`, 0 |

`char` accepts one byte; `signed char` and `unsigned char` are numeric receivers.
Positional Boolean text is `0`, `1`, `true`, `false`, `t`, or `f`, case-insensitively.

Values must be consumed completely, without trimming or locale dependence.
Leading zeroes are decimal. Unsigned receivers accept leading `+` and reject negative signs, including
`-0`. Numeric formats are specified in [scanner.h](include/clap/scanner.h).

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
in `cause()`. The diagnostic from `to_string()` is:

```text
invalid value '256' for '--level': Octet exceeds 255
```

Ordinary input failures use `std::expected`, not exceptions. `std::string` scanning may
allocate; ordinary allocation exceptions still propagate.

Custom `scan_error` messages are borrowed null-terminated strings. Their storage
must remain valid and unchanged while the error or its diagnostic views are used.

Scanner input is not necessarily null-terminated. Custom scanners determine
whether their results own or borrow input.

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

`settings::delimiter` defaults to `","`. `[[=clap::delimiter(";")]]` overrides
it per field. Use `clap::no_delim` or `""` to disable splitting; a field override
can re-enable it. When enabled, both global and field delimiters must be one-byte
strings. Schema construction rejects longer strings at compile time, even if
the delimiter is unused or overridden.
`[[=clap::no_delim]]` is shorthand for `[[=clap::delimiter(clap::no_delim)]]`.
Delimiter annotations apply only to ordinary vectors and may occur once per field.

Empty pieces are preserved, including leading and trailing pieces; an empty
token produces one empty piece. Each piece is scanned separately, and the element
scanner decides its validity. Parsing stops at the first scan error. For
`app --number=1,x,3`, `location()->token` is `"--number=1,x,3"` and
`location()->fragment()` is `"x"`. Invalid numeric elements fail immediately
rather than falling back to `files`.

There is no trimming, CSV quoting, or escape processing. Shell quotes do not
disable splitting: `--include "a,b"` still supplies two elements. Raw remainder
capture passes each whole token unchanged to its element scanner.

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
| `app file 2 batch 10 -- -5` | `"file"` | 2 | `"batch"` | `{10,-5}` |
| `app file 2 7` | `"file"` | 2 | `"7"` | `{}` |

Positions cannot be skipped. Required singles precede optional singles; an
ordinary vector may appear last or have a required single suffix as described below.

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
field. Short input fills the first suffix fields and leaves later fields missing.

A token containing the vector's enabled delimiter belongs
entirely to the vector, along with preceding tokens in the vector/suffix region.
Only tokens after the last delimiter-bearing token can fill suffix fields.
Field overrides apply to routing as well as splitting. Disabling splitting
removes this routing restriction.
This rule applies only within the vector/suffix region, not to required prefixes
or named option values; existing empty-piece, whitespace, and quoting rules remain.

By default, `--` ends option recognition but leaves splitting enabled. Use
`clap::settings{.split_after_separator = false}` to keep subsequent operands
whole, even with a field delimiter override. For example, `app a,b -- "c,d" "out,2026"`
then supplies sources `{"a","b","c,d"}` and destination `"out,2026"`.
Only a recognized separator changes splitting; `--` consumed as an option value is data.

In this layout, an option error or help request may take precedence over an
invalid positional value earlier in the input.

Use `[[=clap::min_items(n)]]` on an ordinary positional vector to require at least
`n` supplied elements (zero by default). With `min_items(1)` on `sources`, `app`
returns `parse_errc::too_few_values` with `error.supplied() == 0`.
One operand leaves `destination` missing.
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
| `app -- add` | `parse_errc::command_recognition_disabled`: `add` reaches the selector after `--` |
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

The selector itself cannot have a member initializer, but a `flatten` wrapper
can initialize it to a child command. If the user omits the optional command,
the parser retains that child after counter and remainder resets without checking
its required arguments. Selecting that child reuses it and requires those
arguments even if the wrapper supplied values for them.
Leave `std::monostate` active initially if you need the returned variant to
distinguish omission from explicit selection.

Each command has an independent option namespace.

### Required prefixes and nested commands

Using `Add` and `List` from above:

```cpp
struct [[=clap::command_name("app")]] Args {
    std::string repository;

    [[=clap::subcommand]]
    std::variant<Add, List> command;
};
```

Required positions are filled before command selection. Optional or variadic
positions before the selector are invalid.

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

`[[=clap::remainder]]` accepts `std::vector<T>` for any supported scalar `T`.
Capture consumes whole tokens without delimiter splitting. Element conversion
and ownership follow `clap::scanner<T>`.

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

The remainder starts empty after member initialization. Capture starts as soon
as all preceding positions are filled. Before the image, `app run --help`
requests help and the `--` separator ends option recognition. Once capture
starts, even `--help` and `--` go to the element scanner unchanged.

Optional positions cannot be skipped to start forwarding. For example, given
`profile TASK [WORKSPACE] [ARG...]` with a raw tail, `profile build -- -x y`
sets `TASK` to `build` and `WORKSPACE` to `-x`, then forwards only `y`.

Conversion stops at the first failure with `parse_errc::invalid_value`.
`location()` identifies the whole rejected token, `cause()` retains the scanner
error, and `to_string()` includes the remainder's label. Ordinary scanner exceptions
propagate.

Each command may have one remainder, which must be its last positional field.
A positional collection or subcommand selector cannot precede a remainder.

> **Warning:** With no preceding position, capture starts immediately. Such a
> command cannot have named fields, and even enabled help options are data.
> Use `app help tools forward` or `app tools help forward` to see help for
> `forward`; `app tools forward --help` forwards `--help`. Default help omits
> the unreachable option from Usage and Options. At the root there is no
> ancestor, so immediate capture leaves no built-in way to request help.

### Help and global settings

```cpp
constexpr clap::settings options{
    .on_repeat = clap::repeat_policy::error,
    .negative_names = true,
    .help_names = {
        clap::short_arg('H'),
        clap::long_arg("usage"),
    },
};

auto result = clap::parse<Args, options>(argc, argv);
```

Global settings apply to the tree; applicable field annotations override them.
`help_names` replaces the default help option names with explicit `short_arg` or
`long_arg` entries without constant actions. When help is enabled, its names
cannot collide with user-declared names.

With the command schema above in **Commands, aliases, and local option scopes**:

| Invocation | Outcome |
| --- | --- |
| `app --usage` | Root help |
| `app help` | Same root help; `help_names` changes only option spellings |
| `app help ls` | `List` help using its canonical path |
| `app list --usage` | `List` help |
| `app --help` | Unknown option: the standard name was replaced |

By default, each command reserves `-h` and `--help` for help. Commands with
children also get a `help` subcommand, recursively, returning the same help text
for the current command when called without arguments. `help [COMMAND...]` follows
a path of child command aliases and returns the final command's help without
constructing commands along the path or requiring their arguments.
Unknown aliases among a target's children are
unknown-command errors; any token after reaching a command without children is
an unexpected-argument error. Options and separators
are not interpreted after `help`; `help --help` and `help help` are currently
unknown-command errors. Its name is reserved among that selector's command
names and aliases. Set `.help=false` to disable both forms and release their
names. The subcommand is recognized only at the selector's position, after any
preceding positional arguments.

The text returned in `help_request::text` has static lifetime. The root name
is inferred from its type or supplied by `command_name`, never taken from `argv[0]`.
`description` supplies text; `value_name` supplies a placeholder.

Placeholders appear only on value-taking spellings; they may also label
positions, collections, selectors, and raw tails.
Labels on flags, counters, or other wholly zero-value fields are invalid.
Help returned by `parse` uses compile-time formatter settings. Computed member
defaults are not displayed.

Help is recognized in normal parse order. Earlier errors remain errors.
The help option ignores later tokens, while the `help` subcommand consumes its
optional command path as described above. A preceding option requiring a value,
an ordinary `--`, or active raw capture prevents interpreting that token as help.

### Customize help

Pass a constant formatter as the third template argument of `parse`:

```cpp
constexpr clap::default_help help{
    .options =
        {
            .header = {"Application manual"},
            .footer = {"Documentation: example.org/manual"},
            .usage = clap::usage::compact,
            .width = 80,
        },
};

auto result = clap::parse<Args, options, help>(argc, argv);
```

`default_help` composes `header`, `usage`, `description`, `arguments_section`,
`options_section`, `commands_section`, and `footer` in that order. Empty blocks
are omitted and nonempty blocks are separated by a blank line. The header and
footer receive the selected schema and canonical command path.

Each category in Options and Commands aligns descriptions after its longest rendered names.
`width` limits each Usage and list-entry line in bytes, including indentation and spacing;
it defaults to 80, and 0 disables wrapping. Narrow layouts stack names and
descriptions.
Usage wraps between rendered entries. Continuations align after `Usage: ` and
the command names preceding the first argument. Oversized entries split to fit;
very narrow widths use reduced indentation.

`help_options::options` holds `clap::options::options`:

- `show` defaults to `true`; set it to `false` to omit all option categories.
- `title` defaults to `"Options:"`; set it to custom text or `std::nullopt`
  to omit just the standard category's heading line. An empty string prints a
  blank heading line. Annotated categories retain their titles.
- `long_value_separator` defaults to `clap::options::value_separator::space`;
  use `equals` for `--name=VALUE`. Short aliases use a space.

Option aliases share a value label after the last value-taking spelling.
Long-only entries reserve the short-alias column.

`Choices:` lists built-in enum scanner aliases for positional arguments and
options with at least one value-taking spelling. Constant-only options such as
`--pdf` and `--html` have no choices list. For a custom enum scanner, neither
help nor diagnostics advertise reflected aliases as choices.
Empty and space-containing aliases appear in
quotes, with spaces shown as `\x20` so they survive line wrapping. For example,
`""`, `"\x20"` and `"AAC\x20LC"` denote the empty string, one space and
`AAC LC`. A literal backslash is doubled. Aliases containing a null byte cannot
be passed through `argv` and are omitted.

Ordinary enum vectors show how each token is handled, for example
`(split on ",")` or `(one per token)`. An alias such as `ac3,eac3` is omitted
when the field splits on commas, but remains a choice when splitting is
disabled or uses a different delimiter. The same rule applies to required
positional arguments following a vector, since a token containing the vector's
delimiter goes to the vector. With `split_after_separator = false`,
positional aliases containing the delimiter are marked `(after -- only)`.
The same marker identifies option-like aliases for whole-token positionals.
Other aliases of the same enumerator are still listed. These display rules
leave the schema's alias list intact.

Set `show_arguments = false` to omit all argument categories.
Set `show_properties = false` to omit generated markers such as `(optional)`,
`(repeatable)` and `(split on ",")`, keeping descriptions and enum choices.
Both default to `true`. These settings affect presentation only.

Use `help_heading` on argument fields to categorize their detail entries, or on
command types to categorize their entries in the parent's command list:

```cpp
struct [[=clap::help_heading("Remote commands:")]] Fetch {};
struct [[=clap::help_heading("Local commands:")]] Commit {};
struct Status {};
struct Args {
    [[=clap::subcommand]] std::variant<Fetch, Status, Commit> command;
};
```

Arguments, Options and Commands group separately. Each kind shows its standard
category first, then explicit categories in first-appearance order; equal heading
bytes coalesce within that kind. Entries keep declaration order within each
category. The help option and `help` subcommand follow unannotated entries in
their respective standard categories. Usage keeps declaration order.
Headings are verbatim, including punctuation, newlines, and embedded nulls;
an explicit empty heading is distinct from no heading.
A command type's heading affects its parent entry, not its own page or arguments.
Custom formatters can read resolved optional text through
`help_field::help_heading()` and `help_schema::help_heading()`.

Argument categories correspond to Rust clap's `Arg::help_heading`; a heading on
a flattened field supplies the scoped presentation role of `flatten` plus
`next_help_heading`. Type-owned subcommand categories are an extension, rather
than Rust's whole-list `subcommand_help_heading`. These are presentation
categories, not argument-validation groups.

`help_options::usage` holds `clap::usage::options`:

- `mode` defaults to `clap::usage::mode::expanded`, which lists options
  individually. `summary` represents optional options with the placeholder,
  keeping required options explicit. `clustered` combines optional,
  non-value-taking entries displayed exactly as one short spelling, sorted
  lexicographically within the cluster.
- `names` defaults to `clap::usage::names::first`, the first declared spelling.
  `prefer_short` and `prefer_long` select the first spelling of that kind,
  falling back to the first declared spelling. `all` shows alternatives in
  declaration order. Name selection applies to required options in `summary`
  mode too.
  Name selection happens first: `[-a | --all]` under `all` stays an intact
  alternative group and never joins a cluster.
- `placeholder` defaults to `{"[OPTIONS]"}` and is used only when
  `mode` is `summary` and optional options exist. Custom text is emitted verbatim;
  empty text suppresses the summary.

Assign a preset to `.usage`: `clap::usage::minimal` sets
`mode=clap::usage::mode::summary`, `detailed` sets
`names=clap::usage::names::all`, and `compact` sets
`mode=clap::usage::mode::clustered` and `names=clap::usage::names::prefer_short`.
These are ordinary `usage::options` constants that can be copied and modified;
other fields retain their defaults. The three modes and four name selections
can be combined freely.

Usage puts named options before positional fields within each command, preserving
positional declaration order. Generated child Usage includes each ancestor's
required options and positional arguments before the selected child's canonical
name. For example, `05_commands work add --help` shows
`Usage: commands WORKSPACE add [-h] TITLE [PRIORITY]`. Optional options and
detail sections describe only the target command. Formatter hooks still receive
the names-only path (`commands add`).

When reachable, the help option follows declared options, while
the short cluster precedes individually displayed options. Required alternatives
use parentheses, such as `(-o FILE | --output FILE)`; value labels appear only on
value-taking bindings. Named collections repeat the whole optional occurrence,
such as `[-I PATH]...`. These controls affect only Usage, not the
Arguments/Options/Commands detail sections or parsing.

Derive from it to replace individual steps while reusing the defaults:

```cpp
struct app_help : clap::default_help {
    constexpr clap::help_item field(const clap::help_schema &command, const clap::help_field &field) const {
        auto item = clap::default_help::field(command, field);
        if (field.identifier.view() == "output")
            item.description += "\nUse '-' for standard output.";
        return item;
    }
};

auto result = clap::parse<Args, options, app_help{}>(argc, argv);
```

Inherited composition honors the concrete formatter's overrides, including
overrides called through reused base steps. `section` receives complete headings,
including punctuation;
`field_usage`, `option_spelling`, `builtin_usage`, `field_details`, `builtin`, and
`command_entry` provide smaller formatting steps. `builtin_usage` formats the
selected spellings of the help option in Usage. `field_usage` and
`option_spelling` customizations are honored; a customized short entry joins
a cluster only if it renders exactly as `[-x]`. Override `usage()` to replace the
whole Usage block. `field`, `builtin`, and `command_entry` return
`{names, description}` items; `items` measures and lays out each list after
these hooks run.
`option_spelling` returns the name only; value labels are placed by `field`
and `field_usage`.

The schema is the parser's existing runtime-readable metadata, including configured
aliases, enum choices, and help option bindings. A field's aliases are obtained with
`command.bindings(field)`. Descendant help uses that child's schema and full
canonical path, with the same formatter throughout the tree.

A complete replacement supplies a const callable taking `const clap::help_schema&`
and `std::string_view` and returning `std::string`. The parser evaluates it at
compile time and stores the result with static lifetime. The default formatter
can also be called directly at runtime with an existing schema and path, producing
an owned string. Passing a child's canonical path renders the same Usage as the
parser. A custom path replaces the entire prefix before the target's arguments.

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
const char *argv[] = {"app", "--threads=bad"};
auto result = clap::parse<Args>(2, argv);
using app_error = clap::parse_error<Args>;
const app_error &error = result.error();
std::cerr << error.to_string() << '\n'; // invalid value 'bad' for '--threads'
// error.code() == clap::parse_errc::invalid_value
// error.context() == clap::input_context::ordinary
// error.starts_attached_value()
// error.location()->argument_index == 1
// error.location()->token == "--threads=bad"
// error.location()->offset == 10
// error.location()->length == 3
// error.location()->fragment() == "bad"
// error.cause().has_value()
```

There is no overload that splits a single command string. Input is
read-only. Parsed `std::string` values own their contents; `std::string_view`
values borrow input as described above.

Parsing stops at the first error, without a partial `Args`. Only the parser
creates `clap::parse_error<Args, Settings>` values. They are read-only and
trivially copyable. Copying, moving, and inspecting an error neither allocate
nor throw. Use `code()` for the `clap::parse_errc` category.

`location()` returns an optional `clap::input_location`. Its `argument_index`
is the original `argv` index and `token` is a `std::string_view` of that whole
token. `offset` and `length` are byte coordinates within `token`; `fragment()`
returns the corresponding `std::string_view`. A scan failure identifies the
entire value or the failing split piece. With the [short groups](#short-groups)
schema, `-vqx` identifies just the unknown member `x`. An explicitly empty value
has a location with length zero. Missing requirements have no location.

`error.context()` returns `clap::input_context::ordinary`, `after_separator`
(after a recognized `--`), or `help_target` (in a `help` path).
`error.starts_attached_value()` is true when the fragment begins an attached
value, not for a later split piece such as `x` in `--number=1,x`.

| Invocation | `error.code()` | `argument_index` in `error.location()` |
| --- | --- | --- |
| `app --unknown` | `unknown_option` | 1 |
| `app --threads bad` | `invalid_value` | 2 |
| `app --threads=bad` | `invalid_value` | 1 |
| `app --threads=` | `invalid_value` | 1 |
| `app --threads` | `missing_value` | 1 |
| `app --color=false` | `unexpected_value` | 1 |
| `app --threads 1 --output a --output b` | `repeated_argument` | 5 |
| `app --threads 1 extra` | `unexpected_argument` | 3 |
| `app` | `missing_required_argument` | No location |

`error.supplied()` returns the number of supplied elements as an optional
`std::size_t`. It has a value only for `too_few_values`.

`error.cause()` retains the exact `clap::scan_error` on conversion failure,
including its borrowed `msg()`. It is empty for all other errors, including
counter overflow, which also uses `invalid_value`.

Built-in scanners report `"Invalid value"` for malformed values, except for the `char` width
diagnostic. Empty character, Boolean, and numeric scans report `end_of_input`;
numeric range causes distinguish positive/negative overflow and underflow.

`error.to_string()` and `std::format("{}", error)` produce the same diagnostic
on demand. Standard string format specifiers apply to the whole message.
Formatting may allocate and throw. The diagnostic uses command-line spellings,
quotes and escapes rejected values (showing an empty value as `''`), and omits
the `argv` index. Only applications with subcommands show the canonical command
path. Missing required options list alternatives with `or`, such as
`'--fast' or '--slow'`.
An unknown long option shows only the spelling before `=`; the full token
remains available in `location()`. A short group identifies the offending
member as well as the group. In an attached short value, `=` is literal.
Missing or invalid enum values and commands list the available choices.
Command choices include the built-in `help` last when enabled; help targets
exclude it. No commands are selectable after `--`.

Built-in enum choices exclude aliases containing a null byte or a delimiter
that would split the value or route a positional suffix to its preceding vector.
The delimiter rule uses the token's original position relative to `--`, even
when conversion happens later. For a missing positional, it uses the context
at the end of input. An option-like alias such as `-no` can reach a whole-token
positional only after `--`. It can also be a later element of a split token,
such as `on,-no`, without a separator.

The location borrows the token bytes, not the `argv` pointer array. Keep those
bytes and any custom scanner message alive and unchanged while reading them or
formatting the error, even after copying or moving it. The `std::string`
returned by `to_string()` owns its text separately.

### Initialization and exceptions

Command types are public-field aggregates supporting `Args{}` and move
construction. `Args{}` runs before parsing; defaults are evaluated once.

Initializers execute even for overridden fields, help, or erroneous input.
Counter/raw-tail values are reset after initialization.

Instantiating `parse` requires valid declarations for the root and every
selectable child, including when inspecting its exception specification.
`parse` is `noexcept` when all required initialization, scanning, assignment,
collection, result-transfer, and destruction operations are nonthrowing.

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
errors. Error formatting with `to_string()` is outside this guarantee.

Duplicate names, repeated singleton annotations, unsupported member types,
incompatible constants, and annotations on inapplicable fields are compile-time
schema errors, not `parse_error` outcomes. CLI repetition policies do not choose
between conflicting declarations. See the complete restrictions and remaining
work in [todo.md](todo.md).

## License

clap is licensed under the [MIT License](LICENSE).
