- `builtins/` — help settings, generated text, and help precedence.
- `commands/` — command selection, aliases, scope, nesting, initialization, and feature interactions.
- `conversion/` — string, string-view, custom-string, filesystem-path, integer, floating-point, Boolean, character, and enum conversion.
- `diagnostics/` — structured errors, borrowed input locations, diagnostic wording, and error precedence.
- `long_arg/` — long-option names, lookup, value consumption, and flags.
- `named_arg/` — named receivers, collections, constants, counters, and field policies.
- `noexcept/` — exception specifications, allocation failures, and exception propagation.
- `positional/` — fixed, optional, and collection positional receivers, including required suffix allocation and delimiter-driven vector routing.
- `routing/` — option/positional routing, interleaving, separators, and raw remainder capture.
- `short_arg/` — short-option names, values, aliases, and grouped spellings.
- `api_contract.cpp` — parse entry-point types, argument bounds, and input preservation.
- `initialization.cpp` — aggregate initialization, initializer exceptions, and counter/remainder resets.
- `integration.cpp` — end-to-end workflows combining multiple parser features.
- `support.hpp` — shared parser test fixtures and assertion helpers.

Use `parse_test::success` for a complete expected result and `inspect` for
field checks while the input is alive. Use `after_input_destruction` only for
results that must outlive the input. `help` checks the result alternative and
returns the static text. For failures, `error` checks the code, original token
and a case-sensitive message fragment. Use `diagnostic_test::diagnostic` from
`diagnostics/support.hpp` when the location, context, count or scanner cause
matters.
