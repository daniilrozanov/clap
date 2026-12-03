# TODO

`CAPABILITIES.md` describes the agreed target behavior. This file tracks
implementation status, decisions and deferred extensions.

## Implemented foundation

- [x] Provide declaration annotations, structural settings and stable storage
  for their text and initializer-list metadata.
- [x] Infer field metadata and validate complete command schemas at compile time,
  including unselected alternatives, names, constants and positional layouts.
- [x] Provide result types and both `parse` entry points: construct `Args{}` and
  reset counters and raw tails in active storage before reading tokens.
- [x] Cover declaration acceptance and rejection, field metadata, initialization
  and public compile-time diagnostics with tests.

## Parser implementation

- [x] Generate specialized field/name dispatch from reflected members and stable
  compile-time bindings. Keep consteval schema validation in `detail/schema.h`
  and parsing in `parse.h`, with separate input and conversion helpers.
- [x] Extend static schema metadata with enum text-to-value tables, command
  aliases, canonical paths and generated help.
- [x] Implement built-in string, character, Boolean and decimal numeric
  conversion, plus receiver-independent lexical recognition of negative numbers.
- [x] Implement enum text conversion.
- [x] Replace the initialization-only stub with a shared cursor and state for
  both input overloads, preserving original input indices.
- [x] Implement fixed positional and named routing, exact aliases, short groups,
  Boolean actions, last-wins assignments and requiredness checks (stages 02–07).
- [x] Complete stages 08–13: optional/default interactions, collections, enum
  conversion, non-Boolean constants, counters and repetition policies.
- [x] Implement command selection and nested scopes, ordinary separators and
  raw remainder capture.
- [x] Generate static help and route help/version outcomes in input order.
- [x] Complete runtime diagnostics, owned argument results, exception boundaries and
  tests for input lifetime and initializer side effects.
- [x] Return static version text and nonallocating structured errors with borrowed
  context and deferred `to_string()` formatting.
- [x] Use nonthrowing `std::from_chars` floating conversion without a stream fallback.
- [x] Expose `nothrow_parseable<Args, Settings>` and conditional `noexcept` on both
  entry points, including recursive command and field-operation analysis.
- [x] Enable the complete existing runtime conformance matrix for supported and rejected
  inputs, including aliases, repetition, invalid-then-valid assignments,
  option-looking values, short groups, command scopes, help/errors and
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

- [ ] Revisit unsigned leading `+`: the current choice below is provisional;
  the user has not made a final decision and intends to change it if needed.
  Other lexical/kebab-case edge cases remain open.
- [ ] Decide when/how defaults undergo user validation with the deferred
  validator API.
- [ ] Decide whether to expose an explicit separator-disable setting.
- [ ] Define any future compile-time help layout customization; no runtime
  formatter or dynamic-default display API is currently approved.
- [ ] Revisit command-level policy overrides only if needed; the initial
  hierarchy is global settings plus fields.

## Parser decisions (2026-12-01)

- Unsigned integers currently accept leading `+`; negative signs, including
  `-0`, remain invalid. This numeric choice is provisional.
- Floating-point conversion follows `std::from_chars` for the receiving type:
  preserve successful results, including subnormals and signed zero, and report
  any out-of-range result (overflow or underflow) as invalid input.
- On command selection, reuse an already constructed matching first variant
  alternative rather than reconstructing it. Selection tracking is separate
  from storage state. Stage 17 command routing implements this; newly selected
  alternatives are initialized and their counters/raw tails reset exactly once.
- Stop at the first input error with static reason text, borrowed argument
  context and the original index. Render owned diagnostic text on demand with
  `parse_error::to_string()`. Within an occurrence, check syntax/value
  availability, then repetition, then conversion. Report missing requirements
  in field declaration order after normal input completion, finishing the
  selected child before checking its parent. Terminal outcomes bypass these checks.
- Static help uses Usage / Arguments / Options / Commands sections with canonical
  paths, aliases, value labels, requiredness, repeatability, enum choices and
  descriptions. It does not evaluate or display runtime member defaults; no
  public help-layout customization API was added.
- All stages 01–18 were enabled without changing existing test sources or
  assertions. The subsequent coverage review added 13 permanent test cases
  (127 inputs) for implementation decisions and edge interactions.
  `tests/parse/coverage.md` now records all 894 passing runtime inputs.
- Verification in the Nix GCC 16.2 development shell: the full build and all
  400 CTest tests pass, with no disabled tests. Parser headers pass standalone
  inclusion with warnings treated as errors and the formatting check.

## Deferred extensions

These are outside the initial feature set, not authorization to implement them.

- [ ] Revisit multi-value occurrences, fixed groups (`--point 10 20`) and comma
  splitting.
- [ ] Revisit structural containers beyond `vector` and custom integer-like counters.
- [ ] Revisit additional numeric formats, including hexadecimal.
- [ ] Revisit Unicode names.
- [ ] Revisit delimiter-triggered forwarding; `after_separator` is not an initial API.
- [ ] Design public converters and individual validators; earlier `converter<T>`,
  `convert_with` and `validate` proposals are not approved.
- [ ] Revisit built-in paths, durations, wide character values and similar types
  only with explicit encoding/format contracts.

Nested wrappers, positional skipping and rejected layouts remain restrictions,
not implicit extension points.

## Решено: explicit long names на GCC 16.2

`clap::long_arg("...")` теперь использует `std::define_static_string`: указатель
в аннотации ссылается на строку со статическим хранением, допустимую для
`reflect_constant`, а не на строковый литерал. Фабрика стала `consteval`.

Явные кейсы включены без ограничений по версии GCC. Проверяются также извлечение
имён, длинные строки, дубликаты и недопустимые символы.

```sh
cmake --build build --target longnames
ctest --test-dir build -R "longnames::" --output-on-failure
```
