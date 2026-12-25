# TODO

API doc comments on public declarations define the agreed behavior, primarily in
`include/clap/parse.h`, `annotations.h`, `scanner.h`, and `settings.h`. This file
tracks implementation status, decisions and deferred extensions.

## Implemented foundation

- [x] Provide declaration annotations and compile-time settings.
- [x] Infer field metadata and validate declarations at parser instantiation,
  including unselected alternatives, names, constants and positional layouts.
- [x] Provide result types and `parse`: construct `Args{}` and
  reset counters and raw tails in active storage before reading tokens.
- [x] Cover declaration acceptance and rejection, field metadata, initialization
  and public compile-time diagnostics with tests.

## Parser

- [x] Support enum aliases, command aliases and canonical paths.
- [x] Implement built-in string, character, Boolean and decimal numeric conversion.
- [x] Support explicit visible ASCII short aliases except `-`, alphanumeric inference,
  and uniform short-option routing.
- [x] Implement enum text conversion.
- [x] Preserve original input indices in diagnostics.
- [x] Implement fixed positional and named routing, exact aliases, short groups,
  Boolean actions, last-wins assignments and requiredness checks.
- [x] Implement optional/default interactions, collections, enum
  conversion, non-Boolean constants, counters and repetition policies.
- [x] Implement configurable delimiter splitting for ordinary named and positional
  vectors, with global settings and field overrides.
- [x] Implement command selection and nested scopes, ordinary separators and
  raw remainder capture.
- [x] Complete runtime diagnostics, owned argument results, exception boundaries and
  tests for input lifetime and initializer side effects.
- [x] Return nonallocating structured errors with borrowed input locations,
  scanner causes and deferred `to_string()` formatting.
- [x] Provide nonthrowing floating-point conversion.
- [x] Provide conditional `noexcept` on `parse` for all selectable commands.
- [x] Enable the complete existing runtime conformance matrix for supported and rejected
  inputs, including aliases, repetition, invalid-then-valid assignments,
  option-looking values, short groups, command scopes and
  separators versus raw capture.
- [ ] Add dedicated compilation/execution coverage for README snippets. The runtime
  matrix covers the features, but is not a snippet-by-snippet README check.
- [ ] Return an error for obviously invalid `argc`/`argv` inputs, including
  negative `argc` and null pointers where the corresponding arguments are
  required. Specify the error representation and exact valid-input preconditions
  before implementing this behavior; do not dereference invalid pointers.

## Open decisions

Resolve each item before implementing dependent behavior; unaffected work need
not wait.

- [ ] Resolve remaining lexical/kebab-case edge cases before implementing
  dependent behavior.
- [ ] Decide when/how defaults undergo user validation with the deferred
  validator API.
- [ ] Decide whether to expose an explicit separator-disable setting.
- [ ] Revisit command-level policy overrides only if needed; the initial
  hierarchy is global settings plus fields.

## Parser decisions (2026-12-01)

- Unsigned integers accept leading `+`; negative signs, including `-0`, remain
  invalid. This is the agreed permanent numeric behavior.
- Floating-point conversion follows `std::from_chars` for the receiving type:
  preserve successful results, including subnormals and signed zero, and report
  any out-of-range result (overflow or underflow) as invalid input.
- Command selection reuses a matching active variant alternative; otherwise it
  initializes the selected alternative and resets its counters and raw tails.
  Active storage alone does not count as command selection.
- Stop at the first input error. Within an occurrence, check syntax/value
  availability, then repetition, then conversion. Report missing
  requirements in field declaration order after normal input completion, finishing
  the selected child before checking its parent. Returning help bypasses these checks.
- Return `parse_errc::command_recognition_disabled` when a token reaches a
  command selector after `--`.
- `parse_result<Args, Settings>` and its read-only `parse_error<Args, Settings>`
  depend on the root arguments and settings, independently of the help formatter.
  The parser produces trivially copyable errors with `code()`, `context()`,
  `starts_attached_value()` and optional `location()`, `cause()` and `supplied()`.
  Construction, copying and inspection neither allocate nor throw. Locations retain the original `argv`
  index, borrowed token and byte range, including zero-length fragments. Missing
  requirements have no location. Keep token bytes and custom scanner messages
  alive and unchanged while in use; the pointer array need not remain alive.
- Ordinary command choices end with built-in `help` when enabled; help targets
  exclude it. Built-in enum choices omit null-containing aliases and respect
  delimiter splitting and suffix routing at the original token position, or at
  end of input for missing positionals. Custom enum scanners advertise no
  reflected choices in diagnostics or help.
- Render one owned diagnostic on demand with `parse_error::to_string()`. Use CLI
  spellings, quote and escape rejected values (empty as `''`), omit the `argv`
  index and include the canonical path only in multi-command applications.
  Join missing required option alternatives with `or`.

## Help

### Implemented

- [x] Generate static help and recognize the help option in input order.
- [x] Add a built-in `help` subcommand recursively to commands with children,
  returning the same help as the help option at the selector's position.
- [x] Accept a path of child command aliases in `help [COMMAND...]` at any nesting
  level, returning the final command's canonical help without selecting or
  initializing commands along the path; report unknown targets and unexpected
  arguments after a command without children in input order.
- [x] Enable the existing runtime conformance coverage for help/errors.
- [x] Select a compile-time formatter object through `parse<Args, Settings, Help>`.
  Reuse the selected command's runtime-readable schema and canonical path.
- [x] Decompose `default_help` into header, usage, description, field and command
  sections, and footer, with inherited steps honoring concrete formatter overrides.
  Support configured header/footer text and direct constexpr/runtime rendering.
- [x] Add `help_options::usage` with `usage::options` controls for display mode,
  name selection and the optional-options placeholder;
  provide `usage::minimal`, `detailed` and `compact`, plus the
  `builtin_usage` formatting hook. Test all 12 mode/name combinations directly
  through `usage()` synopsis output.
- [x] Lay out Options as separately rendered name/description pairs, with aligned
  columns and a configurable total byte width (80 by default, 0 for unlimited).
- [x] Independently hide Options, Arguments, and generated property markers
  through `help_options`, retaining descriptions, enum choices, and parsing behavior.
- [x] Share detail-entry value labels, reserve the short-alias column, and
  select space or equals for long value labels.
- [x] Configure the Options heading as nullable text, defaulting to `"Options:"`.
- [x] Group Options visibility, heading, and value-label style in
  `help_options::options` using `clap::options::options`.
- [x] Align and wrap command entries, including built-in help, using rendered
  name/description pairs and the configured width.
- [x] Apply the configured width to Usage, wrapping rendered entries with
  continuation indentation and splitting oversized entries to fit.

### Agreed behavior (2026-12-01)

- Default help uses Usage / Arguments / Options / Commands sections with canonical
  paths, aliases, value labels, requiredness, repeatability, enum choices and
  descriptions. It does not evaluate or display runtime member defaults.
- Formatter customization operates on existing schema records without repeating
  declaration validation. Parser help remains compile-time generated static text;
  formatting allocations do not affect parsing's exception specification.

### Agreed usage customization (2026-12-14)

- `help_options::usage` follows header/footer and defaults to `usage::options{}`:
  `mode=usage::mode::expanded`, `names=usage::names::first`, and
  `placeholder={"[OPTIONS]"}`.
- `usage::mode::summary` represents optional options with the placeholder,
  keeping required options explicit; `expanded` lists options individually;
  `clustered` combines optional, non-value-taking entries displayed exactly as
  one short spelling, preserving alias-choice groups.
- `usage::names::first` selects the first declared spelling; `prefer_short` and
  `prefer_long` select the first spelling of that kind, falling back to the first
  declared spelling. `all` shows alternatives in declaration order. All three
  modes combine with all four name selections; names still apply to required
  options in `summary` mode.
- `usage::minimal` sets `mode=usage::mode::summary`; `detailed` sets
  `names=usage::names::all`; `compact` sets `mode=usage::mode::clustered` and
  `names=usage::names::prefer_short`. Presets are ordinary `usage::options`
  constants to copy and modify; other fields retain their defaults.
- Named options precede positional fields, whose declaration order is preserved.
  When enabled, the help option follows declared options. A short cluster precedes
  individually displayed options, with its flags sorted lexicographically.
- Use the placeholder only in `summary` mode when optional options exist.
  Custom placeholder text is verbatim; empty text suppresses the summary.
- Select names before clustering. Only optional, non-value-taking entries
  displayed as one short spelling can cluster. Alternative groups such as
  `[-a | --all]` under `all` are never split or clustered. Required alternatives
  use parentheses. Value labels follow each binding's action; named collections
  repeat the whole optional occurrence, such as `[-I PATH]...`.
- Usage settings do not change Arguments/Options/Commands detail sections or
  parsing. Honor `field_usage` and `option_spelling` customizations;
  customized short entries cluster only when rendered exactly as `[-x]`.
  `builtin_usage` formats the selected help option spellings, and `usage()`
  remains overridable.
- Multiple usage forms are outside this feature's scope.

### Open decisions

Resolve each item before implementing dependent behavior; unaffected work need
not wait.

- [ ] Revisit the public help formatter boundary: `help_schema`, `help_field`
  and `help_binding` currently alias `detail` records. Decide what formatters
  should be able to read without exposing the internal schema representation.
- [ ] Define option grouping, brief/detailed views, and runtime
  presentation settings. Usage settings are resolved above; dynamic-default
  display remains unapproved.
- [ ] Decide how runtime help requests retain a selected schema and path for later rendering.
- [ ] Decide display ordering for options outside short-flag clusters.

### Deferred extensions

These are outside the initial feature set, not authorization to implement them.

- [ ] Investigate declarative command grouping, such as Git's categorized help.
  Use one Commands section in the examples for now.
- [ ] Design per-command help settings before implementation, including how
  command-specific settings are declared and inherited. Examples currently
  share one configuration throughout each command tree.
- [ ] Investigate nested command/argument notation for raw tails; examples use
  the generated flat `[COMMAND...]` form.
- [ ] Investigate programs that print help only after usage errors, without a
  help flag. The SSH example currently adds `--help`.
- [ ] Investigate a configurable help option description, such as GNU wording.
  Keep the current “Show help” text for now.
- [ ] Define standalone help access bound to a parser configuration, beyond
  calling a formatter with an existing schema and path.
- [ ] Allow customization of the built-in help subcommand's name; currently it
  is always `help`, independently of `settings::help_names`.
- [ ] Desired: support option handling within the help subcommand, including
  `help --help`. Decide the semantics, separator handling, and which behaviors
  users can customize before implementing. Currently `--help` is matched only
  as a target alias and produces an unknown-command error.
- [ ] Desired: support `help help`. Decide what help it should return and how
  users can customize that behavior before implementing. Currently the built-in
  help command is not a target and `help help` produces an unknown-command error.

## Agreed scanner contract

- Custom textual conversion uses an explicit public `clap::scanner<T>`
  specialization with static `std::expected<T, clap::scan_error>
  scan(std::string_view)`. There is no constructor or stream inference.
- Built-in/string/enum scanners retain existing formats and enum aliases;
  optional/vector remain structural wrappers and custom ranges remain scalar.
  Constants and counters bypass scanners. Raw remainders scan whole tokens
  without delimiter splitting.
- `std::string_view` has a nonthrowing built-in scanner that borrows the complete
  supplied view, including empty input and delimiter-separated pieces.
  Preserve input bytes while using the result. Constant-alias string views use
  static storage. Character pointers have no built-in scanner; custom string
  types use explicit `scanner<T>` specializations without constructor inference.
- `std::filesystem::path` uses direct construction from the complete input view
  with native narrow-character encoding and `auto_format`. Empty input is accepted;
  results own their storage. No existence checks, normalization, or tilde expansion
  are performed. Allocation and encoding-conversion exceptions propagate.
- `scan_error(code)` supplies a default static message. The custom-message
  overload borrows caller-owned null-terminated message storage without
  allocation or copying; it need not have static lifetime. Preserve that storage
  while the error or its diagnostic views are used.
- Scanners return ordinary input failures through `expected`; allocation and
  other ordinary C++ exceptions still propagate. A scan failure reports
  `parse_errc::invalid_value` with the rejected value's location and the exact
  `scan_error` in `cause()`, including its borrowed message. Other errors have
  no cause, including counter overflow, which also reports `invalid_value`.
- Parser instantiation and exception-specification inspection require valid
  declarations for every selectable command. Scanner exceptions contribute to
  the parser's exception specification.
- [ ] Revise the existing custom scanner docs: `scan` must take `std::string_view`
  by value. Parsing and `noexcept` use the same unambiguous call with a temporary view.
- This contract does not approve user validators or the earlier `converter<T>`,
  `convert_with`, or `validate` proposals.

## Agreed remainder contract

- `[[=clap::remainder]]` accepts `std::vector<T>` for every otherwise-supported
  scalar `T` with a valid `clap::scanner<T>`, including built-in numbers, Booleans,
  enums, `std::string`, `std::string_view`, and custom types with explicit
  scanners. Custom strings use the same scanner contract; no new traits,
  constructor fallback, or type inference is introduced.
- Capture starts as soon as the preceding positional fields are filled.
  Pass each remaining whole token unchanged to `scanner<T>` exactly once and
  append converted elements in input order, stopping at the first error.
  Do not split tokens: ignore the global delimiter and keep delimiter
  annotations invalid on remainders.
- Once capture starts, option, help, and command spellings and `--`
  are data for the scanner, which can reject them. Before capture, existing
  required-value, separator, and routing rules still apply. Immediately active
  capture may make help unreachable even when enabled.
- Conversion failures use `parse_errc::invalid_value`, with the whole token in
  `location()->fragment()` and the scanner error in `cause()`. The diagnostic
  includes the remainder's label. Ordinary scanner exceptions propagate.
- `std::string` results own their bytes; `std::string_view` results borrow whole
  tokens from caller storage, which must remain alive and unchanged while the
  views are used. Custom scanners determine their result's ownership and lifetime.
- Preserve eager reset of initializer elements after C++ initialization, before
  reading tokens, including when capture receives no tokens. Preserve existing
  declaration restrictions: one remainder per command, last positional field,
  no preceding positional collection or selector, no named fields in an
  immediately capturing command, and the existing annotation conflicts.

## Agreed delimiter contract

- `settings::delimiter` defaults to `","`. `.delimiter = clap::no_delim` or
  `.delimiter = ""` disables splitting.
- Enabled global and field delimiters must be one-byte strings. Reject longer
  strings at compile time during schema construction, even when unused or overridden.
- `[[=clap::delimiter(";")]]` overrides the global setting, including re-enabling
  splitting when globally disabled. `[[=clap::no_delim]]` is shorthand for
  `[[=clap::delimiter(clap::no_delim)]]`; both it and `[[=clap::delimiter("")]]`
  disable splitting for the annotated field.
- Only ordinary named and positional `std::vector<T>` fields support delimiter
  annotations; reject them on scalar, optional, and raw remainder fields.
  Only one delimiter annotation is allowed per field: repeating `no_delim` or
  mixing it with another delimiter annotation is a duplicate annotation error.
  Raw remainder tokens reach their element scanner unchanged regardless of the
  global delimiter.
- `settings::split_after_separator` defaults to true. When false, the first
  recognized `--` disables splitting and delimiter-driven suffix routing for
  subsequent operands, including field overrides. Keep earlier suffix candidates
  eligible. A `--` consumed by an option or raw remainder is data.
- Each named occurrence consumes one value token, then splits it. Append pieces
  and repeated occurrences in command-line order, preserving duplicates. The
  first supplied element replaces initializer defaults.
- Preserve all empty pieces, including leading/trailing pieces; empty input
  produces one empty piece. The element scanner determines validity. Do not trim
  or process CSV quoting or escapes; shell quotes do not disable splitting.
- Scan each piece separately and stop at the first error. Retain the original
  token and index in `location()` and identify the failed piece with `fragment()`.

## Agreed positional vector suffix contract

- Permit `required singles... -> ordinary vector -> required singles...`,
  including an empty prefix and multiple suffix fields of different supported
  scalar types. Named fields do not affect positional order.
- Reject optional/defaulted singles on either side in this suffix layout,
  a second positional vector, and trailing selectors or remainders. Preserve
  existing optional-prefix layouts when the vector is last, including with a
  positive `min_items` minimum. Vectors permit zero supplied elements unless
  constrained by `min_items`.
- After the vector's minimum is met, final positional tokens fill suffix fields
  in declaration order, one per field.
  Short input fills the first suffix fields and leaves later fields missing,
  not right-aligned.
- A token containing the vector's enabled delimiter belongs
  wholly to the vector, along with preceding tokens in the vector/suffix region.
  Only tokens after the last such token can supply the suffix. Thus `a,b` supplies sources `a,b`
  and leaves destination missing in `sources... destination`. Field overrides
  and existing splitting semantics apply.
  Disabled splitting gives delimiter text no special routing role. Required
  prefixes and named option values retain their own receivers.
- An option error or help request may take precedence over an invalid
  positional value earlier in the input.

## Agreed positional minimum contract

- `[[=clap::min_items(n)]]` applies only to ordinary positional vectors, at most
  once per field. Its required argument is a nonnegative integral value
  representable by `std::size_t`. Named fields, scalars, optionals, selectors,
  counters, and remainders are inapplicable.
- Omission and `min_items(0)` preserve existing behavior. Count supplied vector
  elements, including accepted empty pieces, rather than tokens or initializer
  elements; preserve initializer retention/replacement.
- Operands supply the vector's minimum before its required suffix. Keep all
  pieces of each token in the vector, even when they exceed the minimum.
  Existing delimiter rules, field overrides, and disabled splitting apply.
  With minimum two, `a,b out` supplies two source elements and destination `out`.
- For `min_items(1)` sources followed by required destination, no operands report
  too few source items; one operand supplies the source and reports missing
  destination. Minimum failures use `parse_errc::too_few_values`. The diagnostic
  reports both the minimum and the supplied count. `error.supplied()` has a
  value only for this error.
  Both `location()` and `cause()` are empty.
  Existing requirement-check order, conversion-error precedence, and help
  behavior remain.
- Optional/defaulted prefixes before a trailing vector remain valid with a
  positive minimum and consume operands first. With one such prefix and
  `min_items(1)`, one operand fills the prefix and reports too few vector items;
  two operands satisfy both fields. Existing suffix-layout restrictions remain.

## Deferred extensions

These are outside the initial feature set, not authorization to implement them.

- [ ] Design custom runtime diagnostic reporting once the public metadata
  boundary is settled.
- [ ] Revisit multi-token occurrences and fixed groups (`--point 10 20`).
- [ ] Revisit structural containers beyond `vector` and custom integer-like counters.
- [ ] Revisit additional numeric formats, including hexadecimal.
- [ ] Revisit Unicode names and decide how diagnostics should display malformed
  or truncated UTF-8, including fragments that split a multibyte character.
- [ ] Investigate and likely fix Windows Unicode argument and filesystem-path
  support. Check narrow `argv` encoding and potential character loss, native path
  conversion, and wide-command-line/UTF-8 handling. Agree on the encoding contract
  before changing behavior, and verify non-ASCII paths on Windows.
- [ ] Revisit delimiter-triggered forwarding; `input_context::after_separator`
  describes diagnostics only.
- [ ] Design individual validators; `scanner<T>` is the approved conversion
  customization, while `converter<T>`, `convert_with` and `validate` proposals
  remain unapproved.
- [ ] Revisit built-in durations, wide character values and similar types
  only with explicit encoding/format contracts.

Nested wrappers, positional skipping and rejected layouts remain restrictions,
not implicit extension points.
