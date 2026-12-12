# TODO

API doc comments on public declarations define the agreed behavior, primarily in
`include/clap/parse.h`, `annotations.h`, `scanner.h`, and `settings.h`. This file
tracks implementation status, decisions and deferred extensions.

## Implemented foundation

- [x] Provide declaration annotations, structural settings and stable storage
  for their text and initializer-list metadata.
- [x] Infer field metadata and validate complete command schemas at compile time
  during immutable schema construction required by parser instantiation,
  including unselected alternatives, names, constants and positional layouts.
- [x] Provide result types and `parse`: construct `Args{}` and
  reset counters and raw tails in active storage before reading tokens.
- [x] Cover declaration acceptance and rejection, field metadata, initialization
  and public compile-time diagnostics with tests.

## Parser implementation

- [x] Generate specialized field/name dispatch from reflected members and stable
  compile-time bindings. Immutable command schema construction in
  `detail/schema.h` exclusively owns declaration checks. Parsing
  and exception analysis query persistent schema records, with separate input
  and scanner conversion helpers.
- [x] Extend static schema metadata with enum text-to-value tables, command
  aliases and canonical paths.
- [x] Implement built-in string, character, Boolean and decimal numeric
  conversion, plus receiver-independent lexical recognition of negative numbers.
- [x] Implement enum text conversion.
- [x] Replace the initialization-only stub with a shared cursor and state for
  parsing, preserving original input indices.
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
- [x] Return static version text and nonallocating structured errors with borrowed
  context and deferred `to_string()` formatting.
- [x] Use nonthrowing `std::from_chars` floating conversion without a stream fallback.
- [x] Provide conditional `noexcept` on `parse`, using `nothrow_parseable` as an
  implementation detail of exception analysis, not a supported public
  customization API. Retain coverage of recursive command and field-operation
  analysis and the resulting exception specification.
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
- On command selection, reuse an already constructed matching first variant
  alternative rather than reconstructing it. Selection tracking is separate
  from storage state. Command routing implements this; newly selected
  alternatives are initialized and their counters/raw tails reset exactly once.
- Stop at the first input error with borrowed argument context and the original
  index. Non-scan errors have static reason text; scan failures preserve their
  `scan_error` cause and use its borrowed message as the reason. Render owned
  diagnostic text on demand with `parse_error::to_string()`. Within an occurrence,
  check syntax/value availability, then repetition, then conversion. Report missing
  requirements in field declaration order after normal input completion, finishing
  the selected child before checking its parent. Terminal outcomes bypass these checks.
- The full runtime conformance matrix was enabled without changing existing test
  sources or assertions. The subsequent coverage review added 13 permanent test cases
  (127 inputs) for implementation decisions and edge interactions.
  `tests/parse/README.md` describes the parser test layout.
- Verification in the Nix GCC 16.2 development shell: the full build and all
  400 CTest tests pass, with no disabled tests. Parser headers pass standalone
  inclusion with warnings treated as errors and the formatting check.

## Help

### Implemented

- [x] Help generation queries persistent schema records.
- [x] Extend static schema metadata with generated help.
- [x] Generate static help and route help/version outcomes in input order.
- [x] Add a built-in `help` subcommand recursively to commands with children,
  returning the same help as the help option at the selector's position.
- [x] Accept a path of child command aliases in `help [COMMAND...]` at any nesting
  level, returning the final command's canonical help without selecting or
  initializing commands along the path; report unknown targets and unexpected
  arguments after a command without children in input order.
- [x] Enable the existing runtime conformance coverage for help/errors.

### Agreed behavior (2026-12-01)

- Static help uses Usage / Arguments / Options / Commands sections with canonical
  paths, aliases, value labels, requiredness, repeatability, enum choices and
  descriptions. It does not evaluate or display runtime member defaults; no
  public help-layout customization API was added.

### Open decisions

Resolve each item before implementing dependent behavior; unaffected work need
not wait.

- [ ] Define any future compile-time help layout customization; dynamic-default
  display remains unapproved.

### Deferred extensions

These are outside the initial feature set, not authorization to implement them.

- [ ] Implement the planned `clap::make_help_string<Args>(settings)` API declared
  in public `include/clap/help.h`, reusing the existing detail helpers.
  Implementation remains deferred.
- [ ] Allow customization of the built-in help subcommand's name; currently it
  is always `help`, independently of `settings::help_names`.
- [ ] Desired: support option handling within the help subcommand, including
  `help --help` and `help --version`. Decide the semantics, separator handling,
  and which behaviors users can customize before implementing. Currently these
  tokens are matched only as target aliases and produce unknown-command errors.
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
- Declare `scanner` in the existing public `include/clap/scanner.h`, retain definitions in
  `detail/conversion.h` through `parse.h`/`clap.h`, and put `scan_error` in
  `scan_error.h`.
- `std::filesystem::path` uses direct construction from the complete input view
  with native narrow-character encoding and `auto_format`. Empty input is accepted;
  results own their storage. No existence checks, normalization, or tilde expansion
  are performed. Allocation and encoding-conversion exceptions propagate.
- `scan_error(code)` supplies a default static message. The custom-message
  overload borrows caller-owned null-terminated message storage without
  allocation or copying; it need not have static lifetime. Preserve that storage
  while the error or its diagnostic views are used.
- Scanners return ordinary input failures through `expected`; allocation and
  other ordinary C++ exceptions still propagate. A scan failure keeps
  `parse_errc::invalid_value`, its original context/index, and an optional cause;
  `to_string()` uses the cause's message through `reason`. Non-scan causes are null.
- Parser instantiation requires valid declarations for every selectable command;
  immutable command schema construction exclusively owns declaration checks.
  `nothrow_parseable` is an implementation detail of parse exception analysis,
  not a supported public customization API. It consumes the valid schema and
  checks scanner `noexcept` and other runtime parsing operations without repeating
  declaration checks. There is no independent nonvalidating exception-analysis
  path; inspecting the parser's exception specification also requires valid
  declarations. Retain coverage of these exception-analysis boundaries.
- This contract does not approve user validators or the earlier `converter<T>`,
  `convert_with`, or `validate` proposals. Verification counts above are unchanged;
  they do not establish scanner-refactor verification.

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
- Once capture starts, option, help, version, and command spellings and `--`
  are data for the scanner, which can reject them. Before capture, existing
  required-value, separator, and routing rules still apply. Immediately active
  capture may leave enabled help/version requests unreachable.
- Conversion failures use `parse_errc::invalid_value`, the original input index,
  field context, and scanner error in `cause`. Ordinary scanner exceptions
  propagate.
- `std::string` results own their bytes; `std::string_view` results borrow whole
  tokens from caller storage, which must remain alive and unchanged while the
  views are used. Custom scanners determine their result's ownership and lifetime.
- Preserve eager reset of initializer elements after C++ initialization, before
  reading tokens, including when capture receives no tokens. Preserve existing
  declaration restrictions: one remainder per command, last positional field,
  no preceding positional collection or selector, no named fields in an
  immediately capturing command, and the existing annotation conflicts.

## Agreed delimiter contract

- `settings::delimiter` defaults to `","` and matches an exact string separator,
  including multi-character strings. `.delimiter = clap::no_delim` or
  `.delimiter = ""` disables splitting.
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
- Each named occurrence consumes one value token, then splits it. Append pieces
  and repeated occurrences in command-line order, preserving duplicates. The
  first supplied element replaces initializer defaults.
- Preserve all empty pieces, including leading/trailing pieces; empty input
  produces one empty piece. The element scanner determines validity. Do not trim
  or process CSV quoting or escapes; shell quotes do not disable splitting.
- Scan each piece separately and stop at the first error, retaining the original
  token index and existing field/alias context.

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
- A token containing the vector's enabled, nonempty effective delimiter belongs
  wholly to the vector, along with preceding tokens in the vector/suffix region.
  Only tokens after the last such token can supply the suffix. Thus `a,b` supplies sources `a,b`
  and leaves destination missing in `sources... destination`. Field overrides,
  exact multi-character delimiters, and existing splitting semantics apply.
  Disabled splitting gives delimiter text no special routing role. Required
  prefixes and named option values retain their own receivers.
- An option error or terminal request may take precedence over an invalid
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
  destination. Minimum failures use `parse_errc::missing_required_argument`,
  vector context, and static `reason` text `Expected at least N item(s)` with the
  declared minimum substituted. `argument_index` and `cause` are `nullopt`.
  Existing requirement-check order, conversion-error precedence, and terminal
  request behavior remain.
- Optional/defaulted prefixes before a trailing vector remain valid with a
  positive minimum and consume operands first. With one such prefix and
  `min_items(1)`, one operand fills the prefix and reports too few vector items;
  two operands satisfy both fields. Existing suffix-layout restrictions remain.

## Deferred extensions

These are outside the initial feature set, not authorization to implement them.

- [ ] Revisit multi-token occurrences and fixed groups (`--point 10 20`).
- [ ] Revisit structural containers beyond `vector` and custom integer-like counters.
- [ ] Revisit additional numeric formats, including hexadecimal.
- [ ] Revisit Unicode names.
- [ ] Revisit delimiter-triggered forwarding; `after_separator` is not an initial API.
- [ ] Design individual validators; `scanner<T>` is the approved conversion
  customization, while `converter<T>`, `convert_with` and `validate` proposals
  remain unapproved.
- [ ] Revisit built-in durations, wide character values and similar types
  only with explicit encoding/format contracts.

Nested wrappers, positional skipping and rejected layouts remain restrictions,
not implicit extension points.
