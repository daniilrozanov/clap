# Parse runtime coverage

The full runtime conformance matrix is enabled in `tests/CMakeLists.txt`.
Integration groups combine features; focused groups exercise individual routing
rules and actions, entry points, and initialization.

`argv/` is the main matrix. Invocations include an executable token and exclude
the trailing null pointer from `argc`. Cases check the argc/argv entry point
against independent expectations, including original error indices.

The full build and all **547 CTest tests** pass. CTest also includes declaration,
metadata, compile-only and example tests outside this runtime registry.

The case map below records coverage; CTest totals are not parse-input totals.

## Feature groups

| Focus |
|---|
| Entry points and initialization |
| Fixed positional strings |
| Built-in conversion and negative-token classification |
| Long values, flags and exact lookup |
| Individual short options |
| Short groups |
| Mixed positional and named routing |
| Presence, defaults and optional receivers |
| Positional and named collections |
| Enum conversion |
| Constant actions |
| Counters and overflow |
| Repetition and negative-name policies |
| Ordinary separator |
| Raw remainder |
| Root help, version and terminal ordering |
| Command selection, scope, nesting and interactions |
| Integration workflows |

## Cases

Paths are relative to this directory. Section references refer to
[`CAPABILITIES.md`](../../CAPABILITIES.md).

| CAPABILITIES | File | Test case |
|---|---|---|
| 11.1 | argv/api_contract.cpp | argv skips executable even when it looks like help |
| 2.4 | argv/initialization_base.cpp | initializers run before an empty invocation returns |
| 11.3 | argv/initialization_base.cpp | initializer exceptions propagate |
| 2.3–2.4 | argv/initialization_base.cpp | initialization resets counters and raw storage |
| 7 | argv/positional_fixed.cpp | fixed positionals are assigned in order |
| 7, 11.2 | argv/positional_fixed.cpp | fixed positional count errors identify the input boundary |
| 2.2 | argv/positional_fixed.cpp | fixed positionals preserve argument bytes |
| 2.2, 11.1 | argv/positional_fixed.cpp | positional strings own input |
| 2.4 | argv/positional_fixed.cpp | positional parsing does not require aggregate assignment |
| 5.1–5.2 | argv/conversion_integer.cpp | integer conversion checks both type boundaries |
| 5.1–5.2 | argv/conversion_integer.cpp | integers use complete decimal input |
| 5.2 | argv/conversion_floating.cpp | floating conversion accepts decimal notation |
| 5.1–5.2 | argv/conversion_floating.cpp | floating conversion rejects nondecimal and incomplete values |
| 5.2 | argv/conversion_floating.cpp | floating conversion retains the receiver range |
| 5.2 | argv/conversion_floating.cpp | long double conversion retains precision beyond double |
| 5.3 | argv/conversion_boolean_char.cpp | positional bool accepts all ASCII case variants |
| 5.3 | argv/conversion_boolean_char.cpp | positional bool rejects other words |
| 2.2 | argv/conversion_boolean_char.cpp | char means exactly one byte |
| 4.3 | argv/lexical_negative.cpp | negative decimals route to positional receivers |
| 4.3 | argv/lexical_negative.cpp | negative numeric classification does not retry conversion |
| 4.3 | argv/lexical_negative.cpp | malformed negative tokens have no positional fallback |
| 5.1–5.2 | argv/numeric_edges.cpp | provisional unsigned plus preserves range and sign validation |
| 5.2 | argv/numeric_edges.cpp | floating boundaries follow from_chars range and preserve signed zero |
| 5.2 | argv/numeric_edges.cpp | floating halfway boundaries round to the nearest even value |
| 4.1 | argv/long_values.cpp | long value forms preserve supplied text |
| 6.1 | argv/long_values.cpp | long aliases share last wins |
| 4.1 | argv/long_values.cpp | long value consumes one token per occurrence |
| 5.1, 11.2 | argv/long_values.cpp | long conversion errors preserve the original value index |
| 2.4 | argv/long_values.cpp | long assignments run initializers before updating storage |
| 2.2, 11.1 | argv/long_values.cpp | long value strings own their storage |
| 11.1–11.2 | argv/long_values.cpp | diagnostic context borrows live input across error copies and moves |
| 2.3, 4.1, 11.2 | argv/long_values.cpp | long value errors preserve indices |
| 6.2 | argv/long_flags.cpp | long flags assign rather than toggle |
| 4.2 | argv/long_flags.cpp | long flag rejects attached value |
| 3.1–3.2 | argv/long_lookup.cpp | explicit long names are matched exactly |
| 3.1–3.2 | argv/long_lookup.cpp | inferred long names and declared aliases address one field |
| 4.2 | argv/short_options.cpp | short options accept separate and attached values |
| 3.2 | argv/short_options.cpp | short and long namespaces are separate |
| 4.1 | argv/short_options.cpp | short value requires a token |
| 3.2, 6.1 | argv/short_options.cpp | short aliases share assignments with long aliases |
| 4.2, 11.2 | argv/short_options.cpp | short names and conversion errors preserve indices |
| 6.2 | argv/short_options.cpp | short Boolean aliases assign explicit opposite values |
| 4.2 | argv/short_groups.cpp | short groups execute actions in input order |
| 4.2, 11.2 | argv/short_groups.cpp | short group reports bad member at original index |
| 4.2, 11.2 | argv/short_groups.cpp | short group value keeps the source token index |
| 4.3 | argv/mixed_flags.cpp | flag position does not change positional order |
| 4.3 | argv/mixed_flags.cpp | multiple flags may surround positional arguments |
| 4.3 | argv/mixed_values.cpp | named value position does not change positional order |
| 4.3 | argv/mixed_values.cpp | unknown option is not positional |
| 4.1, 4.3 | argv/mixed_values.cpp | named value consumption leaves the next positional slot available |
| 2.3, 11.2 | argv/diagnostic_order.cpp | missing requirements follow declaration order across field roles |
| 2.3, 6.2 | argv/presence_named.cpp | optional named fields preserve or replace initializers |
| 2.4 | argv/presence_named.cpp | CLI assignment does not recalculate dependent defaults |
| 2.3 | argv/presence_named.cpp | explicit empty defaults differ from implicit initialization |
| 2.3 | argv/presence_named.cpp | optional absence preserves either nullopt or a value |
| 2.2–2.3, 6.2 | argv/presence_named.cpp | named optional supports every builtin value receiver |
| 7 | argv/positional_optional.cpp | optional positionals fill from left to right |
| 7 | argv/positional_optional.cpp | default does not allow positional skipping |
| 2.2–2.3, 7 | argv/positional_optional.cpp | positional optional supports every builtin value receiver |
| 6.4, 7 | argv/positional_collection.cpp | positional collection preserves defaults until first element |
| 7 | argv/positional_collection.cpp | optional positional singles fill before the trailing collection |
| 4.3, 5.1 | argv/positional_collection.cpp | positional collections still recognize value options |
| 2.2, 7 | argv/positional_collection.cpp | positional collection supports every builtin element |
| 6.4 | argv/collections_named.cpp | named collections replace defaults then accumulate |
| 4.1 | argv/collections_named.cpp | named collections consume one value |
| 5.1 | argv/collections_named.cpp | named collection conversion stops on the first bad element |
| 2.2, 6.4 | argv/collections_named.cpp | named collection supports permitted builtin elements |
| 2.2, 11.1 | argv/collections_named.cpp | collection strings survive input destruction |
| 5.4 | argv/conversion_enum.cpp | enum names infer kebab-case and explicit aliases extend or replace them |
| 5.4 | argv/conversion_enum.cpp | enum lookup is exact and not numeric |
| 5.4 | argv/conversion_enum.cpp | distinct enumerators may share an underlying value |
| 2.2, 5.4 | argv/conversion_enum.cpp | enum conversion works with each receiver shape |
| 5.1, 5.4 | argv/conversion_enum.cpp | enum errors are not rerouted or repaired by later assignments |
| 6.1 | argv/constant_actions.cpp | constant and value aliases execute in order |
| 6.1 | argv/constant_actions.cpp | constant aliases are required zero-value actions |
| 6.1 | argv/constant_actions.cpp | constant-only fields still require an occurrence |
| 6.1 | argv/constant_actions.cpp | typed constants engage optional storage without text conversion |
| 2.2, 6.1 | argv/constant_actions.cpp | constant strings have independent mutable storage |
| 2.2, 6.1 | argv/constant_actions.cpp | constant actions support scalar and optional builtin receivers |
| 2.2, 6.1, 11.1 | argv/metadata_bytes.cpp | constant text preserves embedded nul in independent optional storage |
| 6.3 | argv/counters.cpp | counter aliases execute increment and reset in order |
| 6.3, 11.2 | argv/counters.cpp | counter overflow is checked before each increment |
| 6.3 | argv/counters.cpp | signed counter constants may be negative |
| 2.4, 6.3 | argv/counters.cpp | counter initializer executes before reset and increment |
| 4.2, 6.3 | argv/counters.cpp | counter groups continue through flags until a value-taking name |
| 6.1, 6.5 | argv/repeat_policy.cpp | repeat policy is shared by aliases |
| 6.5 | argv/repeat_policy.cpp | field policy overrides global repeat policy |
| 6.5 | argv/repeat_policy.cpp | repeat policy resolves global and field settings |
| 6.1–6.2 | argv/repeat_policy.cpp | repeat rejection applies to scalar optional and Boolean receivers |
| 6.5 | argv/repeat_policy.cpp | repeat rejection excludes counter and collection accumulation |
| 5.1, 6.1 | argv/repeat_policy.cpp | repeat policy does not hide an invalid first occurrence |
| 3.3 | argv/negative_names.cpp | negative names are generated only when enabled |
| 3.3 | argv/negative_names.cpp | field negative names override global policy |
| 3.3, 6.5 | argv/negative_names.cpp | negative name policy resolves global and field settings |
| 3.3 | argv/negative_names.cpp | negative generation keeps explicit aliases without guessing actions |
| 3.3, 6.1–6.2 | argv/negative_names.cpp | generated opposite names share repetition policy |
| 4.1–4.2, 6.1, 11.2 | argv/diagnostic_order.cpp | value availability precedes repetition and repetition precedes conversion |
| 6.1, 11.2 | argv/diagnostic_order.cpp | constant syntax errors precede repetition rejection |
| 9.1 | argv/separator.cpp | separator disables option recognition |
| 9.1 | argv/separator.cpp | separator preserves allocation conversion and requiredness |
| 4.1–4.2, 9.1 | argv/separator.cpp | named value can consume separator without disabling recognition |
| 9.1–9.2 | argv/separator.cpp | separator does not switch collection receivers |
| 9.2–9.3 | argv/remainder.cpp | remainder captures without interpreting tokens |
| 9.3 | argv/remainder.cpp | raw capture preserves empty long and malformed-looking values |
| 9.2–9.3 | argv/remainder.cpp | raw activation follows the positional prefix not a delimiter |
| 2.2, 11.1 | argv/remainder.cpp | raw strings survive input destruction |
| 10 | argv/help_order.cpp | help terminates before missing checks and later errors |
| 10 | argv/help_order.cpp | earlier input error is not hidden by help |
| 4.2, 10 | argv/help_order.cpp | help is recognized in short groups in input order |
| 5.1, 10 | argv/help_order.cpp | help cannot rescue earlier conversion errors |
| 2.4, 10 | argv/help_order.cpp | help runs initializers once before returning |
| 3.4, 10 | argv/help_content.cpp | root help describes names actions labels and descriptions |
| 10 | argv/help_content.cpp | help distinguishes requiredness and collection repeatability |
| 10, 11.1 | argv/help_content.cpp | help text survives result and input destruction |
| 3.4, 5.4, 10 | argv/help_content.cpp | help describes enum choices and labels only value-taking aliases |
| 10 | argv/builtin_settings.cpp | help settings replace rather than extend names |
| 10 | argv/builtin_settings.cpp | disabled help names may be used by user fields |
| 10 | argv/builtin_settings.cpp | version enablement distinguishes missing and empty text |
| 10 | argv/builtin_settings.cpp | custom version aliases replace default names |
| 10 | argv/builtin_settings.cpp | first terminal request determines the outcome |
| 2.4, 10 | argv/builtin_settings.cpp | version initialization precedes requests |
| 10, 11.1 | argv/builtin_settings.cpp | version text has static immutable storage |
| 4.2, 10, 11.2 | argv/builtin_settings.cpp | terminal long names reject attached values before returning |
| 4.1, 10 | argv/terminal_modes.cpp | terminal spellings may be ordinary named values |
| 9.1–9.3, 10 | argv/terminal_modes.cpp | separator and raw capture suppress terminal recognition |
| 6.1, 6.3, 10 | argv/terminal_modes.cpp | terminal requests do not mask repetition or overflow errors |
| 10, 11.1 | argv/metadata_bytes.cpp | version text preserves embedded nul in static storage |
| 10, 11.1 | argv/metadata_bytes.cpp | long version text outlives settings input and result |
| 8.1 | argv/commands_selection.cpp | command selection uses canonical names and aliases |
| 3.2, 8.1 | argv/commands_selection.cpp | command aliases replace inferred names unless explicitly included |
| 4.1, 8.2 | argv/commands_selection.cpp | selection follows the required positional prefix |
| 8.1 | argv/commands_selection.cpp | required command is not implicitly selected |
| 8.1 | argv/commands_selection.cpp | optional selection still rejects unknown commands |
| 5.1, 8.1–8.2 | argv/commands_selection.cpp | parent conversion failure does not search for a command |
| 8.2 | argv/commands_scope.cpp | command selection switches option namespace |
| 8.1–8.2 | argv/commands_scope.cpp | command scope has no parent or future-child fallback |
| 8.1–8.2 | argv/commands_nested.cpp | nested commands share the input cursor |
| 11.2 | argv/commands_nested.cpp | nested conversion error uses original argv index |
| 2.3, 8.1–8.2 | argv/commands_nested.cpp | requiredness is checked only along the selected command path |
| 2.4, 8.1 | argv/commands_initialization.cpp | newly selected child initializes once and resets active storage |
| 2.4, 8.1 | argv/commands_initialization.cpp | unselected monostate does not initialize a child |
| 8.1, 11.3 | argv/commands_initialization.cpp | selected child initializer exceptions propagate |
| 2.4, 8.1 | argv/commands_lifetime.cpp | selected first alternative reuses initialized storage |
| 2.4, 8.1 | argv/commands_lifetime.cpp | selecting a different alternative initializes and resets it once |
| 8.2, 11.2 | argv/diagnostic_order.cpp | missing child requirements precede missing parent requirements |
| 10 | argv/commands_help.cpp | child help bypasses parent missing required fields |
| 3.2, 10 | argv/commands_help.cpp | command help uses canonical paths rather than invocation aliases |
| 10 | argv/commands_help.cpp | root help returns before selecting a child |
| 10, 11.2 | argv/commands_help.cpp | immediate child error precedes parent missing required checks |
| 3.2, 10 | argv/commands_help.cpp | nested help includes the canonical ancestor path |
| 8.2 | argv/commands_modes.cpp | parent accumulation finishes when the child is selected |
| 9.1 | argv/commands_modes.cpp | separator inside a child disables recognition for its remaining input |
| 9.2–9.3 | argv/commands_modes.cpp | child remainder captures before separator recognition |
| 8.1, 9.1 | argv/commands_modes.cpp | separator cannot satisfy required command selection |
| 6.5, 8.2 | argv/commands_settings.cpp | global settings and field overrides apply inside children |
| 10 | argv/commands_settings.cpp | custom help propagates but version lookup stays at root |
| 4, 6.4, 7 | argv/integration.cpp | workflow combines positional aliases and includes |
| 6.3, 8 | argv/integration.cpp | workflow combines parent options and nested commands |
| 8, 9.2–9.3 | argv/integration.cpp | workflow forwards a raw child command |
| 5.1, 6.1, 10 | argv/integration.cpp | workflow converts repeated values before terminal requests |

## Diagnostic and exception-boundary groups

These groups cover runtime diagnostics and exception specifications. Unevaluated
`noexcept` expressions, type traits, concepts and reflection-driven checks add
no parse inputs. Template cases cover every instantiated receiver type.

| File | Test case |
|---|---|
| errors.cpp | structured diagnostics preserve exact option messages |
| errors.cpp | structured diagnostics preserve exact positional and command messages |
| errors.cpp | structured errors expose nonthrowing metadata and defer formatting |
| errors.cpp | static diagnostic context survives input destruction |
| errors.cpp | borrowed diagnostics retain bytes independently of the input pointer array |
| noexcept/schema.cpp | empty schemas are nothrow parseable |
| noexcept/schema.cpp | builtin scalar schemas are nothrow parseable |
| noexcept/schema.cpp | optional builtin scalar schemas are nothrow parseable |
| noexcept/schema.cpp | named flags with negative names are nothrow parseable |
| noexcept/schema.cpp | counter reset increment and constant actions are nothrow parseable |
| noexcept/schema.cpp | numeric and enum constant-only schemas are nothrow parseable |
| noexcept/schema.cpp | nothrow default member initializers retain a nothrow specification |
| noexcept/schema.cpp | required nested commands are nothrow when every child is nothrow |
| noexcept/schema.cpp | optional nested commands are nothrow when every child is nothrow |
| noexcept/schema.cpp | help version and repetition settings preserve nothrow parsing |
| noexcept/schema.cpp | root version settings do not reserve child option names during noexcept analysis |
| noexcept/schema.cpp | deleted whole aggregate assignment does not prevent nothrow parsing |
| noexcept/schema.cpp | copy fallback during whole result movement remains nothrow |
| noexcept/schema.cpp | string scalar and optional schemas are potentially throwing |
| noexcept/schema.cpp | positional vectors are potentially throwing |
| noexcept/schema.cpp | named vectors are potentially throwing |
| noexcept/schema.cpp | raw remainder strings are potentially throwing |
| noexcept/schema.cpp | constant-only string schemas remain potentially throwing |
| noexcept/schema.cpp | potentially throwing int initialization makes parsing potentially throwing |
| noexcept/schema.cpp | initialization exceptions propagate before ordinary help and version outcomes |
| noexcept/schema.cpp | counter initialization exceptions propagate before reset |
| noexcept/schema.cpp | later required children affect noexcept even when unselected |
| noexcept/schema.cpp | later optional children affect noexcept even with monostate initially active |
| noexcept/schema.cpp | nested throwing children affect noexcept without throwing at root construction |
| noexcept/schema.cpp | unused allocating children still make parsing potentially throwing |
| noexcept/schema.cpp | potentially throwing aggregate destruction prevents nothrow parsing |
| noexcept/allocations.cpp | parser error construction survives allocation failure |
| noexcept/allocations.cpp | terminal requests and nested scalar results survive allocation failure |
| noexcept/allocations.cpp | string conversion allocation failures propagate |
| noexcept/allocations.cpp | collection insertion allocation failures propagate |
| noexcept/allocations.cpp | raw capture allocation failures propagate |
| noexcept/allocations.cpp | constant string allocation failures propagate |
| noexcept/allocations.cpp | diagnostic formatting allocation failures occur outside parsing |
| noexcept/commands.cpp | reset handles valueless command storage left by a nonthrowing initializer |
| noexcept/commands.cpp | valueless command storage does not prevent terminal or error outcomes |

The reset-only command case exercises `reset_fields`, not `parse`. Diagnostic
formatting fault injection exercises `to_string()` after the initial parse.

## Platform-dependent coverage

The extra-precision `long double` case explicitly skips on platforms where
`long double` has no more precision than `double`; its input must not be recorded
as passing there.

Floating-point boundary tests cover argc/argv parsing and all three floating types.
Underflow and overflow follow `std::from_chars`; subnormal acceptance is checked
against the standard library's conversion capability for the receiving type.

## Contract boundaries

The diagnostic matrix checks the error outcome, agreed category,
original index and case-insensitive semantic context. `errors.cpp` additionally
fixes the exact `to_string()` wording while inspecting the structured fields.
The separator-before-selector case with a remaining command-looking
token checks rejection without choosing between competing error categories.
Help checks schema content, canonical names and lifetime without a full layout
snapshot; enum help also checks which alias consumes a value.

The cases enforce the agreed choices:

- Reuse an already constructed matching command alternative; initialize a newly
  selected alternative once and reset its counters/raw tails.
- Check syntax/value availability before repetition, then conversion.
- Check missing requirements in declaration order within a scope, and in the
  selected child before its parent.
- Preserve embedded NUL bytes in constant strings and version text.

Unsigned leading `+` tests carry the `[provisional]` tag: they protect the current
agreed behavior, while the final policy remains open in [`todo.md`](../../todo.md).

Exact valid `argc`/`argv` preconditions and invalid-input error representation
still need agreement; these cases do not invent that contract.

Declaration validation and inferred metadata remain covered by the existing
schema, argument and compile-only suites outside this runtime registry.
