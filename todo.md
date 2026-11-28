# TODO

`CAPABILITIES.md` describes the agreed target behavior. This file tracks
implementation status, decisions and deferred extensions.

## Implemented foundation

- [x] Provide declaration annotations, structural settings and stable storage
  for their text and initializer-list metadata.
- [x] Infer field metadata and validate complete command schemas at compile time,
  including unselected alternatives, names, constants and positional layouts.
- [x] Provide result types and both `parse` entry points as initialization-only
  stubs: construct `Args{}` and reset counters and raw tails in active storage.
- [x] Cover declaration acceptance and rejection, field metadata, initialization
  and public compile-time diagnostics with tests.

## Initial parser implementation

- [ ] Build runtime-usable static schema metadata, including enum text-to-value
  tables, command aliases and canonical paths. Validation currently uses
  temporary metadata; it does not retain a complete runtime schema.
- [ ] Implement built-in string, character, Boolean, enum and decimal numeric
  conversion, plus lexical recognition of negative numeric tokens.
- [ ] Replace the initialization-only stub with a shared cursor and state for
  both input overloads, preserving original input indices.
- [ ] Implement positional and named routing, short groups, per-alias actions,
  repetition, collections, counters and requiredness checks.
- [ ] Implement command selection and nested scopes, ordinary separators and
  raw remainder capture.
- [ ] Generate static help and route help/version outcomes in input order.
- [ ] Complete runtime diagnostics, owned results, exception boundaries and
  tests for input lifetime and initializer side effects.
- [ ] Add runtime and README conformance coverage for supported and rejected
  inputs, including aliases, repetition, invalid-then-valid assignments,
  option-looking values, short groups, command scopes, help/errors and
  separators versus raw capture.
- [ ] Return an error for obviously invalid `argc`/`argv` inputs, including
  negative `argc` and null pointers where the corresponding arguments are
  required. Specify the error representation and exact valid-input preconditions
  before implementing this behavior; do not dereference invalid pointers.

## Open decisions

Resolve each item before implementing dependent behavior; unaffected work need
not wait.

- [ ] Specify remaining numeric lexical and kebab-case edge cases, including
  unsigned leading `+` and floating-point underflow.
- [ ] Decide whether selection of the already constructed first variant
  alternative reuses it or reconstructs it, including initializer side effects.
- [ ] Define error precedence when multiple errors apply to one token, and the
  order for reporting multiple missing requirements.
- [ ] Decide when/how defaults undergo user validation with the deferred
  validator API.
- [ ] Decide whether to expose an explicit separator-disable setting.
- [ ] Define any future compile-time help layout customization; no runtime
  formatter or dynamic-default display API is currently approved.
- [ ] Revisit command-level policy overrides only if needed; the initial
  hierarchy is global settings plus fields.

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
cmake --build build/dev --target longnames
ctest --test-dir build/dev -R "longnames::" --output-on-failure
```
