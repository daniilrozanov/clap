# Parse runtime coverage

The runtime suite follows the implementation stages below. Each executable can
be enabled by removing its `DISABLED` argument in `tests/CMakeLists.txt`.
Later stages combine earlier features; early groups do not require later routing
or actions. Stage 01 exercises initialization without token processing.

`argv/` is the main matrix. Every invocation includes an executable token and
excludes the trailing null pointer from `argc`. `span/` is a compact alternate
entry-point suite, including byte strings that cannot be represented by `argv`.
Equivalence cases check both overloads against independent expectations.

`Passed / total` counts concrete parse inputs, including section paths, table
rows and template instantiations. An argv/span pair counts as two inputs.
These are neither assertion counts nor CTest test counts. Disabled inputs count
as zero passed, even if an initialization-only stub happens to accept them.

Status: ✅ all passed; ❌ at least one failed; ⏸️ disabled;
◐ some passed, with the remaining inputs disabled.

All runtime executables compile in the Nix GCC 16.2 development environment.
Only the three stage-01 executables are enabled. Runtime implementation beyond
initialization remains unverified; compiling the matrix is not conformance.

## Stages

| Stage | Focus | Passed / total |
|---|---|---|
| 01 | Entry points and initialization | 11 / 11 ✅ |
| 02 | Fixed positional strings | 0 / 17 ⏸️ |
| 03 | Built-in conversion and negative-token classification | 0 / 211 ⏸️ |
| 04 | Long values, flags and exact lookup | 0 / 31 ⏸️ |
| 05 | Individual short options | 0 / 15 ⏸️ |
| 06 | Short groups | 0 / 10 ⏸️ |
| 07 | Mixed positional and named routing | 0 / 38 ⏸️ |
| 08 | Presence, defaults and optional receivers | 0 / 78 ⏸️ |
| 09 | Positional and named collections | 0 / 83 ⏸️ |
| 10 | Enum conversion | 0 / 22 ⏸️ |
| 11 | Constant actions | 0 / 44 ⏸️ |
| 12 | Counters and overflow | 0 / 41 ⏸️ |
| 13 | Repetition and negative-name policies | 0 / 33 ⏸️ |
| 14 | Ordinary separator | 0 / 9 ⏸️ |
| 15 | Raw remainder | 0 / 14 ⏸️ |
| 16 | Root help, version and terminal ordering | 0 / 47 ⏸️ |
| 17 | Command selection, scope, nesting and interactions | 0 / 58 ⏸️ |
| 18 | Integration workflows | 0 / 5 ⏸️ |
| **Total** | | **11 / 767 ◐** |

## Cases

Paths are relative to this directory. Section references refer to
[`CAPABILITIES.md`](../../CAPABILITIES.md).

| Stage / CAPABILITIES | File | Test case | Passed / total |
|---|---|---|---|
| 01 / 11.1 | argv/api_contract.cpp | argv skips executable even when it looks like help | 4 / 4 ✅ |
| 01 / 2.4 | argv/initialization_base.cpp | initializers run before an empty invocation returns | 1 / 1 ✅ |
| 01 / 11.3 | argv/initialization_base.cpp | initializer exceptions propagate | 3 / 3 ✅ |
| 01 / 2.3–2.4 | argv/initialization_base.cpp | initialization resets counters and raw storage | 2 / 2 ✅ |
| 01 / 11.1 | span/api_contract.cpp | empty span has no executable token | 1 / 1 ✅ |
| 02 / 7 | argv/positional_fixed.cpp | fixed positionals are assigned in order | 0 / 4 ⏸️ |
| 02 / 7, 11.2 | argv/positional_fixed.cpp | fixed positional count errors identify the input boundary | 0 / 4 ⏸️ |
| 02 / 2.2, 5.1 | argv/positional_fixed.cpp | fixed positionals preserve argument bytes | 0 / 7 ⏸️ |
| 02 / 2.2, 11.1 | argv/positional_fixed.cpp | positional strings own input | 0 / 1 ⏸️ |
| 02 / 2.4 | argv/positional_fixed.cpp | positional parsing does not require aggregate assignment | 0 / 1 ⏸️ |
| 03 / 5.1–5.2 | argv/conversion_integer.cpp | integer conversion checks both type boundaries | 0 / 40 ⏸️ |
| 03 / 5.1–5.2 | argv/conversion_integer.cpp | integers use complete decimal input | 0 / 16 ⏸️ |
| 03 / 5.2 | argv/conversion_floating.cpp | floating conversion accepts decimal notation | 0 / 18 ⏸️ |
| 03 / 5.1–5.2 | argv/conversion_floating.cpp | floating conversion rejects nondecimal and incomplete values | 0 / 39 ⏸️ |
| 03 / 5.2 | argv/conversion_floating.cpp | floating conversion retains the receiver range | 0 / 6 ⏸️ |
| 03 / 5.2 | argv/conversion_floating.cpp | long double conversion retains precision beyond double | 0 / 1 ⏸️ |
| 03 / 5.3 | argv/conversion_boolean_char.cpp | positional bool accepts all ASCII case variants | 0 / 54 ⏸️ |
| 03 / 5.3 | argv/conversion_boolean_char.cpp | positional bool rejects other words | 0 / 8 ⏸️ |
| 03 / 2.2 | argv/conversion_boolean_char.cpp | char means exactly one byte | 0 / 6 ⏸️ |
| 03 / 4.3 | argv/lexical_negative.cpp | negative decimals route to positional receivers | 0 / 5 ⏸️ |
| 03 / 4.3 | argv/lexical_negative.cpp | negative numeric classification does not retry conversion | 0 / 2 ⏸️ |
| 03 / 4.3 | argv/lexical_negative.cpp | malformed negative tokens have no positional fallback | 0 / 4 ⏸️ |
| 03 / 11.1 | span/positional_and_indices.cpp | span starts parsing at the first supplied token | 0 / 4 ⏸️ |
| 03 / 11.2 | span/positional_and_indices.cpp | span positional errors adjust indices but retain context | 0 / 6 ⏸️ |
| 03 / 2.2, 11.1 | span/text_bytes.cpp | span string preserves and owns embedded nul | 0 / 1 ⏸️ |
| 03 / 2.2 | span/text_bytes.cpp | span char accepts a nul byte | 0 / 1 ⏸️ |
| 04 / 4.1 | argv/long_values.cpp | long value forms preserve supplied text | 0 / 6 ⏸️ |
| 04 / 6.1 | argv/long_values.cpp | long aliases share last wins | 0 / 1 ⏸️ |
| 04 / 4.1 | argv/long_values.cpp | long value consumes one token per occurrence | 0 / 1 ⏸️ |
| 04 / 5.1, 11.2 | argv/long_values.cpp | long conversion errors preserve the original value index | 0 / 3 ⏸️ |
| 04 / 2.4 | argv/long_values.cpp | long assignments run initializers before updating storage | 0 / 2 ⏸️ |
| 04 / 2.2, 11.1 | argv/long_values.cpp | long value strings own their storage | 0 / 1 ⏸️ |
| 04 / 11.1–11.2 | argv/long_values.cpp | diagnostic strings own their storage | 0 / 1 ⏸️ |
| 04 / 2.3, 4.1, 11.2 | argv/long_values.cpp | long value errors preserve indices | 0 / 2 ⏸️ |
| 04 / 6.2 | argv/long_flags.cpp | long flags assign rather than toggle | 0 / 5 ⏸️ |
| 04 / 4.2 | argv/long_flags.cpp | long flag rejects attached value | 0 / 1 ⏸️ |
| 04 / 3.1–3.2 | argv/long_lookup.cpp | explicit long names are matched exactly | 0 / 5 ⏸️ |
| 04 / 3.1–3.2 | argv/long_lookup.cpp | inferred long names and declared aliases address one field | 0 / 3 ⏸️ |
| 05 / 4.2 | argv/short_options.cpp | short options accept separate and attached values | 0 / 5 ⏸️ |
| 05 / 3.2 | argv/short_options.cpp | short and long namespaces are separate | 0 / 2 ⏸️ |
| 05 / 4.1 | argv/short_options.cpp | short value requires a token | 0 / 1 ⏸️ |
| 05 / 3.2, 6.1 | argv/short_options.cpp | short aliases share assignments with long aliases | 0 / 2 ⏸️ |
| 05 / 4.2, 11.2 | argv/short_options.cpp | short names and conversion errors preserve indices | 0 / 3 ⏸️ |
| 05 / 6.2 | argv/short_options.cpp | short Boolean aliases assign explicit opposite values | 0 / 2 ⏸️ |
| 06 / 4.2 | argv/short_groups.cpp | short groups execute actions in input order | 0 / 5 ⏸️ |
| 06 / 4.2, 11.2 | argv/short_groups.cpp | short group reports bad member at original index | 0 / 2 ⏸️ |
| 06 / 4.2, 11.2 | argv/short_groups.cpp | short group value keeps the source token index | 0 / 3 ⏸️ |
| 07 / 4.3 | argv/mixed_flags.cpp | flag position does not change positional order | 0 / 6 ⏸️ |
| 07 / 4.3 | argv/mixed_flags.cpp | multiple flags may surround positional arguments | 0 / 2 ⏸️ |
| 07 / 4.3 | argv/mixed_values.cpp | named value position does not change positional order | 0 / 6 ⏸️ |
| 07 / 4.3 | argv/mixed_values.cpp | unknown option is not positional | 0 / 1 ⏸️ |
| 07 / 4.1, 4.3 | argv/mixed_values.cpp | named value consumption leaves the next positional slot available | 0 / 3 ⏸️ |
| 07 / 4.1–4.2, 11.1 | span/named_and_indices.cpp | span named values agree with argv for each spelling | 0 / 8 ⏸️ |
| 07 / 11.2 | span/named_and_indices.cpp | span named value errors use zero-based original indices | 0 / 12 ⏸️ |
| 08 / 2.3, 6.2 | argv/presence_named.cpp | optional named fields preserve or replace initializers | 0 / 5 ⏸️ |
| 08 / 2.4 | argv/presence_named.cpp | CLI assignment does not recalculate dependent defaults | 0 / 1 ⏸️ |
| 08 / 2.3 | argv/presence_named.cpp | explicit empty defaults differ from implicit initialization | 0 / 2 ⏸️ |
| 08 / 2.3 | argv/presence_named.cpp | optional absence preserves either nullopt or a value | 0 / 2 ⏸️ |
| 08 / 2.2–2.3, 6.2 | argv/presence_named.cpp | named optional supports every builtin value receiver | 0 / 32 ⏸️ |
| 08 / 7 | argv/positional_optional.cpp | optional positionals fill from left to right | 0 / 3 ⏸️ |
| 08 / 7 | argv/positional_optional.cpp | default does not allow positional skipping | 0 / 1 ⏸️ |
| 08 / 2.2–2.3, 7 | argv/positional_optional.cpp | positional optional supports every builtin value receiver | 0 / 32 ⏸️ |
| 09 / 6.4, 7 | argv/positional_collection.cpp | positional collection preserves defaults until first element | 0 / 3 ⏸️ |
| 09 / 7 | argv/positional_collection.cpp | optional positional singles fill before the trailing collection | 0 / 3 ⏸️ |
| 09 / 4.3, 5.1 | argv/positional_collection.cpp | positional collections still recognize value options | 0 / 2 ⏸️ |
| 09 / 2.2, 7 | argv/positional_collection.cpp | positional collection supports every builtin element | 0 / 32 ⏸️ |
| 09 / 6.4 | argv/collections_named.cpp | named collections replace defaults then accumulate | 0 / 4 ⏸️ |
| 09 / 4.1 | argv/collections_named.cpp | named collections consume one value | 0 / 1 ⏸️ |
| 09 / 5.1 | argv/collections_named.cpp | named collection conversion stops on the first bad element | 0 / 1 ⏸️ |
| 09 / 2.2, 6.4 | argv/collections_named.cpp | named collection supports permitted builtin elements | 0 / 30 ⏸️ |
| 09 / 2.2, 11.1 | argv/collections_named.cpp | collection strings survive input destruction | 0 / 1 ⏸️ |
| 09 / 6.4, 7, 11.1–11.2 | span/collections.cpp | span collections share allocation and default replacement | 0 / 6 ⏸️ |
| 10 / 5.4 | argv/conversion_enum.cpp | enum aliases replace or retain identifiers explicitly | 0 / 5 ⏸️ |
| 10 / 5.4 | argv/conversion_enum.cpp | enum lookup is exact and not numeric | 0 / 3 ⏸️ |
| 10 / 5.4 | argv/conversion_enum.cpp | distinct enumerators may share an underlying value | 0 / 2 ⏸️ |
| 10 / 2.2, 5.4 | argv/conversion_enum.cpp | enum conversion works with each receiver shape | 0 / 6 ⏸️ |
| 10 / 5.1, 5.4 | argv/conversion_enum.cpp | enum errors are not rerouted or repaired by later assignments | 0 / 2 ⏸️ |
| 10 / 5.4, 11.1–11.2 | span/enums.cpp | span enum aliases match argv conversion | 0 / 4 ⏸️ |
| 11 / 6.1 | argv/constant_actions.cpp | constant and value aliases execute in order | 0 / 4 ⏸️ |
| 11 / 6.1 | argv/constant_actions.cpp | constant aliases are required zero-value actions | 0 / 3 ⏸️ |
| 11 / 6.1 | argv/constant_actions.cpp | constant-only fields still require an occurrence | 0 / 2 ⏸️ |
| 11 / 6.1 | argv/constant_actions.cpp | typed constants engage optional storage without text conversion | 0 / 1 ⏸️ |
| 11 / 2.2, 6.1 | argv/constant_actions.cpp | constant strings have independent mutable storage | 0 / 2 ⏸️ |
| 11 / 2.2, 6.1 | argv/constant_actions.cpp | constant actions support scalar and optional builtin receivers | 0 / 32 ⏸️ |
| 12 / 6.3 | argv/counters.cpp | counter aliases execute increment and reset in order | 0 / 3 ⏸️ |
| 12 / 6.3, 11.2 | argv/counters.cpp | counter overflow is checked before each increment | 0 / 32 ⏸️ |
| 12 / 6.3 | argv/counters.cpp | signed counter constants may be negative | 0 / 1 ⏸️ |
| 12 / 2.4, 6.3 | argv/counters.cpp | counter initializer executes before reset and increment | 0 / 1 ⏸️ |
| 12 / 4.2, 6.3 | argv/counters.cpp | counter groups continue through flags until a value-taking name | 0 / 4 ⏸️ |
| 13 / 6.1, 6.5 | argv/repeat_policy.cpp | repeat policy is shared by aliases | 0 / 2 ⏸️ |
| 13 / 6.5 | argv/repeat_policy.cpp | field policy overrides global repeat policy | 0 / 1 ⏸️ |
| 13 / 6.5 | argv/repeat_policy.cpp | repeat policy resolves global and field settings | 0 / 6 ⏸️ |
| 13 / 6.1–6.2 | argv/repeat_policy.cpp | repeat rejection applies to scalar optional and Boolean receivers | 0 / 4 ⏸️ |
| 13 / 6.5 | argv/repeat_policy.cpp | repeat rejection excludes counter and collection accumulation | 0 / 1 ⏸️ |
| 13 / 5.1, 6.1 | argv/repeat_policy.cpp | repeat policy does not hide an invalid first occurrence | 0 / 1 ⏸️ |
| 13 / 3.3 | argv/negative_names.cpp | negative names are generated only when enabled | 0 / 3 ⏸️ |
| 13 / 3.3 | argv/negative_names.cpp | field negative names override global policy | 0 / 1 ⏸️ |
| 13 / 3.3, 6.5 | argv/negative_names.cpp | negative name policy resolves global and field settings | 0 / 6 ⏸️ |
| 13 / 3.3 | argv/negative_names.cpp | negative generation keeps explicit aliases without guessing actions | 0 / 4 ⏸️ |
| 13 / 3.3, 6.1–6.2 | argv/negative_names.cpp | generated opposite names share repetition policy | 0 / 4 ⏸️ |
| 14 / 9.1 | argv/separator.cpp | separator disables option recognition | 0 / 2 ⏸️ |
| 14 / 9.1 | argv/separator.cpp | separator preserves allocation conversion and requiredness | 0 / 3 ⏸️ |
| 14 / 4.1–4.2, 9.1 | argv/separator.cpp | named value can consume separator without disabling recognition | 0 / 3 ⏸️ |
| 14 / 9.1–9.2 | argv/separator.cpp | separator does not switch collection receivers | 0 / 1 ⏸️ |
| 15 / 9.2–9.3 | argv/remainder.cpp | remainder captures without interpreting tokens | 0 / 4 ⏸️ |
| 15 / 9.3 | argv/remainder.cpp | raw capture preserves empty long and malformed-looking values | 0 / 2 ⏸️ |
| 15 / 9.2–9.3 | argv/remainder.cpp | raw activation follows the positional prefix not a delimiter | 0 / 2 ⏸️ |
| 15 / 2.2, 11.1 | argv/remainder.cpp | raw strings survive input destruction | 0 / 1 ⏸️ |
| 15 / 9.1–9.3, 11.1 | span/modes.cpp | span separator and raw mode agree with argv | 0 / 4 ⏸️ |
| 15 / 2.2, 9.3, 11.1 | span/modes.cpp | span remainder preserves embedded nul and owns its text | 0 / 1 ⏸️ |
| 16 / 10 | argv/help_order.cpp | help terminates before missing checks and later errors | 0 / 1 ⏸️ |
| 16 / 10 | argv/help_order.cpp | earlier input error is not hidden by help | 0 / 1 ⏸️ |
| 16 / 4.2, 10 | argv/help_order.cpp | help is recognized in short groups in input order | 0 / 3 ⏸️ |
| 16 / 5.1, 10 | argv/help_order.cpp | help cannot rescue earlier conversion errors | 0 / 2 ⏸️ |
| 16 / 2.4, 10 | argv/help_order.cpp | help runs initializers once before returning | 0 / 1 ⏸️ |
| 16 / 3.4, 10 | argv/help_content.cpp | root help describes names actions labels and descriptions | 0 / 1 ⏸️ |
| 16 / 10 | argv/help_content.cpp | help distinguishes requiredness and collection repeatability | 0 / 3 ⏸️ |
| 16 / 10, 11.1 | argv/help_content.cpp | help text survives result and input destruction | 0 / 2 ⏸️ |
| 16 / 10 | argv/builtin_settings.cpp | help settings replace rather than extend names | 0 / 6 ⏸️ |
| 16 / 10 | argv/builtin_settings.cpp | disabled help names may be used by user fields | 0 / 2 ⏸️ |
| 16 / 10 | argv/builtin_settings.cpp | version enablement distinguishes missing and empty text | 0 / 3 ⏸️ |
| 16 / 10 | argv/builtin_settings.cpp | custom version aliases replace default names | 0 / 3 ⏸️ |
| 16 / 10 | argv/builtin_settings.cpp | first terminal request determines the outcome | 0 / 3 ⏸️ |
| 16 / 2.4, 10 | argv/builtin_settings.cpp | version initialization precedes requests | 0 / 1 ⏸️ |
| 16 / 10, 11.1 | argv/builtin_settings.cpp | version text owns independent mutable storage | 0 / 2 ⏸️ |
| 16 / 4.1, 10 | argv/terminal_modes.cpp | terminal spellings may be ordinary named values | 0 / 2 ⏸️ |
| 16 / 9.1–9.3, 10 | argv/terminal_modes.cpp | separator and raw capture suppress terminal recognition | 0 / 3 ⏸️ |
| 16 / 6.1, 6.3, 10 | argv/terminal_modes.cpp | terminal requests do not mask repetition or overflow errors | 0 / 2 ⏸️ |
| 16 / 10, 11.1 | span/outcomes.cpp | span help has the same content and independent input lifetime | 0 / 2 ⏸️ |
| 16 / 10, 11.1 | span/outcomes.cpp | span version owns application text | 0 / 2 ⏸️ |
| 16 / 10, 11.2 | span/outcomes.cpp | span terminal requests do not hide earlier errors | 0 / 2 ⏸️ |
| 17 / 8.1 | argv/commands_selection.cpp | command selection uses canonical names and aliases | 0 / 4 ⏸️ |
| 17 / 3.2, 8.1 | argv/commands_selection.cpp | command aliases replace inferred names unless explicitly included | 0 / 6 ⏸️ |
| 17 / 4.1, 8.2 | argv/commands_selection.cpp | selection follows the required positional prefix | 0 / 4 ⏸️ |
| 17 / 8.1 | argv/commands_selection.cpp | required command is not implicitly selected | 0 / 2 ⏸️ |
| 17 / 8.1 | argv/commands_selection.cpp | optional selection still rejects unknown commands | 0 / 1 ⏸️ |
| 17 / 5.1, 8.1–8.2 | argv/commands_selection.cpp | parent conversion failure does not search for a command | 0 / 1 ⏸️ |
| 17 / 8.2 | argv/commands_scope.cpp | command selection switches option namespace | 0 / 2 ⏸️ |
| 17 / 8.1–8.2 | argv/commands_scope.cpp | command scope has no parent or future-child fallback | 0 / 3 ⏸️ |
| 17 / 8.1–8.2 | argv/commands_nested.cpp | nested commands share the input cursor | 0 / 1 ⏸️ |
| 17 / 11.2 | argv/commands_nested.cpp | nested conversion error uses original argv index | 0 / 1 ⏸️ |
| 17 / 2.3, 8.1–8.2 | argv/commands_nested.cpp | requiredness is checked only along the selected command path | 0 / 4 ⏸️ |
| 17 / 2.4, 8.1 | argv/commands_initialization.cpp | newly selected child initializes once and resets active storage | 0 / 1 ⏸️ |
| 17 / 2.4, 8.1 | argv/commands_initialization.cpp | unselected monostate does not initialize a child | 0 / 1 ⏸️ |
| 17 / 8.1, 11.3 | argv/commands_initialization.cpp | selected child initializer exceptions propagate | 0 / 1 ⏸️ |
| 17 / 10 | argv/commands_help.cpp | child help bypasses parent missing required fields | 0 / 1 ⏸️ |
| 17 / 3.2, 10 | argv/commands_help.cpp | command help uses canonical paths rather than invocation aliases | 0 / 2 ⏸️ |
| 17 / 10 | argv/commands_help.cpp | root help returns before selecting a child | 0 / 1 ⏸️ |
| 17 / 10, 11.2 | argv/commands_help.cpp | immediate child error precedes parent missing required checks | 0 / 1 ⏸️ |
| 17 / 3.2, 10 | argv/commands_help.cpp | nested help includes the canonical ancestor path | 0 / 2 ⏸️ |
| 17 / 8.2 | argv/commands_modes.cpp | parent accumulation finishes when the child is selected | 0 / 1 ⏸️ |
| 17 / 9.1 | argv/commands_modes.cpp | separator inside a child disables recognition for its remaining input | 0 / 1 ⏸️ |
| 17 / 9.2–9.3 | argv/commands_modes.cpp | child remainder captures before separator recognition | 0 / 2 ⏸️ |
| 17 / 8.1, 9.1 | argv/commands_modes.cpp | separator cannot satisfy required command selection | 0 / 2 ⏸️ |
| 17 / 6.5, 8.2 | argv/commands_settings.cpp | global settings and field overrides apply inside children | 0 / 3 ⏸️ |
| 17 / 10 | argv/commands_settings.cpp | custom help propagates but version lookup stays at root | 0 / 4 ⏸️ |
| 17 / 8.1–8.2, 11.2 | span/commands.cpp | span nested commands preserve the original index base | 0 / 6 ⏸️ |
| 18 / 4, 6.4, 7 | argv/integration.cpp | workflow combines positional aliases and includes | 0 / 1 ⏸️ |
| 18 / 6.3, 8 | argv/integration.cpp | workflow combines parent options and nested commands | 0 / 1 ⏸️ |
| 18 / 8, 9.2–9.3 | argv/integration.cpp | workflow forwards a raw child command | 0 / 1 ⏸️ |
| 18 / 5.1, 6.1, 10 | argv/integration.cpp | workflow converts repeated values before terminal requests | 0 / 2 ⏸️ |

The extra-precision `long double` input is counted for the current platform.
The case explicitly skips on platforms where `long double` has no more precision
than `double`; it must not be recorded as a passing input there.

## Contract boundaries

Diagnostics check the error outcome, agreed category, original index and
case-insensitive semantic context without prescribing sentence layout or
punctuation. The separator-before-selector case with a remaining command-looking
token checks rejection without choosing between competing error categories.
Help checks schema content, canonical names and lifetime without a layout snapshot.

The following remain dependent on decisions in [`todo.md`](../../todo.md):

- Unsigned leading `+` and floating-point underflow.
- Reuse versus reconstruction of an already constructed first command alternative.
- Priority among errors applying to the same token.
- Ordering among multiple missing requirements.
- Exact valid `argc`/`argv` preconditions and invalid-input error representation.

Declaration validation and inferred metadata remain covered by the existing
schema, argument and compile-only suites outside this runtime registry.
