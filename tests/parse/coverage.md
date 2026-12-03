# Parse runtime coverage

All stages 01–18 are enabled in `tests/CMakeLists.txt`. Later stages combine
earlier features; early groups do not require later routing or actions.
Stage 01 exercises entry points and initialization.

`argv/` is the main matrix. Every invocation includes an executable token and
excludes the trailing null pointer from `argc`. `span/` also covers byte strings
that cannot be represented by `argv`. Equivalence cases check both overloads
against independent expectations, including original error indices.

`Passed / total` counts concrete parse inputs, including section paths, table
rows and template instantiations. An argv/span pair counts as two inputs.
These are neither assertion counts nor CTest test counts.

Counts describe the current Nix GCC 16.2 development environment, with additional
diagnostic and exception-boundary groups recorded separately from stages 01–18.
The full build and all **556 CTest tests** pass with examples enabled. CTest also
includes declaration, metadata, compile-only and example tests outside this
runtime registry.

## Stages

| Stage | Focus | Passed / total |
|---|---|---|
| 01 | Entry points and initialization | 11 / 11 ✅ |
| 02 | Fixed positional strings | 17 / 17 ✅ |
| 03 | Built-in conversion and negative-token classification | 759 / 759 ✅ |
| 04 | Long values, flags and exact lookup | 31 / 31 ✅ |
| 05 | Individual short options | 15 / 15 ✅ |
| 06 | Short groups | 10 / 10 ✅ |
| 07 | Mixed positional and named routing | 46 / 46 ✅ |
| 08 | Presence, defaults and optional receivers | 78 / 78 ✅ |
| 09 | Positional and named collections | 83 / 83 ✅ |
| 10 | Enum conversion | 36 / 36 ✅ |
| 11 | Constant actions | 47 / 47 ✅ |
| 12 | Counters and overflow | 41 / 41 ✅ |
| 13 | Repetition and negative-name policies | 49 / 49 ✅ |
| 14 | Ordinary separator | 9 / 9 ✅ |
| 15 | Raw remainder | 14 / 14 ✅ |
| 16 | Root help, version and terminal ordering | 60 / 60 ✅ |
| 17 | Command selection, scope, nesting and interactions | 68 / 68 ✅ |
| 18 | Integration workflows | 5 / 5 ✅ |
| **Stage total** | | **1379 / 1379 ✅** |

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
| 02 / 7 | argv/positional_fixed.cpp | fixed positionals are assigned in order | 4 / 4 ✅ |
| 02 / 7, 11.2 | argv/positional_fixed.cpp | fixed positional count errors identify the input boundary | 4 / 4 ✅ |
| 02 / 2.2 | argv/positional_fixed.cpp | fixed positionals preserve argument bytes | 7 / 7 ✅ |
| 02 / 2.2, 11.1 | argv/positional_fixed.cpp | positional strings own input | 1 / 1 ✅ |
| 02 / 2.4 | argv/positional_fixed.cpp | positional parsing does not require aggregate assignment | 1 / 1 ✅ |
| 03 / 5.1–5.2 | argv/conversion_integer.cpp | integer conversion checks both type boundaries | 40 / 40 ✅ |
| 03 / 5.1–5.2 | argv/conversion_integer.cpp | integers use complete decimal input | 16 / 16 ✅ |
| 03 / 5.2 | argv/conversion_floating.cpp | floating conversion accepts decimal notation | 54 / 54 ✅ |
| 03 / 5.1–5.2 | argv/conversion_floating.cpp | floating conversion rejects nondecimal and incomplete values | 198 / 198 ✅ |
| 03 / 5.2 | argv/conversion_floating.cpp | floating conversion retains the receiver range | 12 / 12 ✅ |
| 03 / 5.2 | argv/conversion_floating.cpp | long double conversion retains precision beyond double | 2 / 2 ✅ |
| 03 / 5.3 | argv/conversion_boolean_char.cpp | positional bool accepts all ASCII case variants | 54 / 54 ✅ |
| 03 / 5.3 | argv/conversion_boolean_char.cpp | positional bool rejects other words | 8 / 8 ✅ |
| 03 / 2.2 | argv/conversion_boolean_char.cpp | char means exactly one byte | 6 / 6 ✅ |
| 03 / 4.3 | argv/lexical_negative.cpp | negative decimals route to positional receivers | 5 / 5 ✅ |
| 03 / 4.3 | argv/lexical_negative.cpp | negative numeric classification does not retry conversion | 2 / 2 ✅ |
| 03 / 4.3 | argv/lexical_negative.cpp | malformed negative tokens have no positional fallback | 4 / 4 ✅ |
| 03 / 11.1 | span/positional_and_indices.cpp | span starts parsing at the first supplied token | 4 / 4 ✅ |
| 03 / 11.2 | span/positional_and_indices.cpp | span positional errors adjust indices but retain context | 6 / 6 ✅ |
| 03 / 2.2, 11.1 | span/text_bytes.cpp | span string preserves and owns embedded nul | 1 / 1 ✅ |
| 03 / 2.2 | span/text_bytes.cpp | span char accepts a nul byte | 1 / 1 ✅ |
| 03 / 5.1–5.2 | argv/numeric_edges.cpp | provisional unsigned plus preserves range and sign validation | 40 / 40 ✅ |
| 03 / 5.2 | argv/numeric_edges.cpp | floating boundaries follow from_chars range and preserve signed zero | 252 / 252 ✅ |
| 03 / 5.2 | argv/numeric_edges.cpp | floating halfway boundaries round to the nearest even value | 54 / 54 ✅ |
| 04 / 4.1 | argv/long_values.cpp | long value forms preserve supplied text | 6 / 6 ✅ |
| 04 / 6.1 | argv/long_values.cpp | long aliases share last wins | 1 / 1 ✅ |
| 04 / 4.1 | argv/long_values.cpp | long value consumes one token per occurrence | 1 / 1 ✅ |
| 04 / 5.1, 11.2 | argv/long_values.cpp | long conversion errors preserve the original value index | 3 / 3 ✅ |
| 04 / 2.4 | argv/long_values.cpp | long assignments run initializers before updating storage | 2 / 2 ✅ |
| 04 / 2.2, 11.1 | argv/long_values.cpp | long value strings own their storage | 1 / 1 ✅ |
| 04 / 11.1–11.2 | argv/long_values.cpp | diagnostic context borrows live input across error copies and moves | 1 / 1 ✅ |
| 04 / 2.3, 4.1, 11.2 | argv/long_values.cpp | long value errors preserve indices | 2 / 2 ✅ |
| 04 / 6.2 | argv/long_flags.cpp | long flags assign rather than toggle | 5 / 5 ✅ |
| 04 / 4.2 | argv/long_flags.cpp | long flag rejects attached value | 1 / 1 ✅ |
| 04 / 3.1–3.2 | argv/long_lookup.cpp | explicit long names are matched exactly | 5 / 5 ✅ |
| 04 / 3.1–3.2 | argv/long_lookup.cpp | inferred long names and declared aliases address one field | 3 / 3 ✅ |
| 05 / 4.2 | argv/short_options.cpp | short options accept separate and attached values | 5 / 5 ✅ |
| 05 / 3.2 | argv/short_options.cpp | short and long namespaces are separate | 2 / 2 ✅ |
| 05 / 4.1 | argv/short_options.cpp | short value requires a token | 1 / 1 ✅ |
| 05 / 3.2, 6.1 | argv/short_options.cpp | short aliases share assignments with long aliases | 2 / 2 ✅ |
| 05 / 4.2, 11.2 | argv/short_options.cpp | short names and conversion errors preserve indices | 3 / 3 ✅ |
| 05 / 6.2 | argv/short_options.cpp | short Boolean aliases assign explicit opposite values | 2 / 2 ✅ |
| 06 / 4.2 | argv/short_groups.cpp | short groups execute actions in input order | 5 / 5 ✅ |
| 06 / 4.2, 11.2 | argv/short_groups.cpp | short group reports bad member at original index | 2 / 2 ✅ |
| 06 / 4.2, 11.2 | argv/short_groups.cpp | short group value keeps the source token index | 3 / 3 ✅ |
| 07 / 4.3 | argv/mixed_flags.cpp | flag position does not change positional order | 6 / 6 ✅ |
| 07 / 4.3 | argv/mixed_flags.cpp | multiple flags may surround positional arguments | 2 / 2 ✅ |
| 07 / 4.3 | argv/mixed_values.cpp | named value position does not change positional order | 6 / 6 ✅ |
| 07 / 4.3 | argv/mixed_values.cpp | unknown option is not positional | 1 / 1 ✅ |
| 07 / 4.1, 4.3 | argv/mixed_values.cpp | named value consumption leaves the next positional slot available | 3 / 3 ✅ |
| 07 / 4.1–4.2, 11.1 | span/named_and_indices.cpp | span named values agree with argv for each spelling | 8 / 8 ✅ |
| 07 / 11.2 | span/named_and_indices.cpp | span named value errors use zero-based original indices | 12 / 12 ✅ |
| 07 / 2.3, 11.2 | argv/diagnostic_order.cpp | missing requirements follow declaration order across field roles | 8 / 8 ✅ |
| 08 / 2.3, 6.2 | argv/presence_named.cpp | optional named fields preserve or replace initializers | 5 / 5 ✅ |
| 08 / 2.4 | argv/presence_named.cpp | CLI assignment does not recalculate dependent defaults | 1 / 1 ✅ |
| 08 / 2.3 | argv/presence_named.cpp | explicit empty defaults differ from implicit initialization | 2 / 2 ✅ |
| 08 / 2.3 | argv/presence_named.cpp | optional absence preserves either nullopt or a value | 2 / 2 ✅ |
| 08 / 2.2–2.3, 6.2 | argv/presence_named.cpp | named optional supports every builtin value receiver | 32 / 32 ✅ |
| 08 / 7 | argv/positional_optional.cpp | optional positionals fill from left to right | 3 / 3 ✅ |
| 08 / 7 | argv/positional_optional.cpp | default does not allow positional skipping | 1 / 1 ✅ |
| 08 / 2.2–2.3, 7 | argv/positional_optional.cpp | positional optional supports every builtin value receiver | 32 / 32 ✅ |
| 09 / 6.4, 7 | argv/positional_collection.cpp | positional collection preserves defaults until first element | 3 / 3 ✅ |
| 09 / 7 | argv/positional_collection.cpp | optional positional singles fill before the trailing collection | 3 / 3 ✅ |
| 09 / 4.3, 5.1 | argv/positional_collection.cpp | positional collections still recognize value options | 2 / 2 ✅ |
| 09 / 2.2, 7 | argv/positional_collection.cpp | positional collection supports every builtin element | 32 / 32 ✅ |
| 09 / 6.4 | argv/collections_named.cpp | named collections replace defaults then accumulate | 4 / 4 ✅ |
| 09 / 4.1 | argv/collections_named.cpp | named collections consume one value | 1 / 1 ✅ |
| 09 / 5.1 | argv/collections_named.cpp | named collection conversion stops on the first bad element | 1 / 1 ✅ |
| 09 / 2.2, 6.4 | argv/collections_named.cpp | named collection supports permitted builtin elements | 30 / 30 ✅ |
| 09 / 2.2, 11.1 | argv/collections_named.cpp | collection strings survive input destruction | 1 / 1 ✅ |
| 09 / 6.4, 7, 11.1–11.2 | span/collections.cpp | span collections share allocation and default replacement | 6 / 6 ✅ |
| 10 / 5.4 | argv/conversion_enum.cpp | enum names infer kebab-case and explicit aliases extend or replace them | 12 / 12 ✅ |
| 10 / 5.4 | argv/conversion_enum.cpp | enum lookup is exact and not numeric | 7 / 7 ✅ |
| 10 / 5.4 | argv/conversion_enum.cpp | distinct enumerators may share an underlying value | 2 / 2 ✅ |
| 10 / 2.2, 5.4 | argv/conversion_enum.cpp | enum conversion works with each receiver shape | 6 / 6 ✅ |
| 10 / 5.1, 5.4 | argv/conversion_enum.cpp | enum errors are not rerouted or repaired by later assignments | 2 / 2 ✅ |
| 10 / 5.4, 11.1–11.2 | span/enums.cpp | span enum aliases match argv conversion | 4 / 4 ✅ |
| 10 / 5.1, 5.4 | span/metadata_bytes.cpp | enum aliases compare bytes beyond embedded nul | 3 / 3 ✅ |
| 11 / 6.1 | argv/constant_actions.cpp | constant and value aliases execute in order | 4 / 4 ✅ |
| 11 / 6.1 | argv/constant_actions.cpp | constant aliases are required zero-value actions | 3 / 3 ✅ |
| 11 / 6.1 | argv/constant_actions.cpp | constant-only fields still require an occurrence | 2 / 2 ✅ |
| 11 / 6.1 | argv/constant_actions.cpp | typed constants engage optional storage without text conversion | 1 / 1 ✅ |
| 11 / 2.2, 6.1 | argv/constant_actions.cpp | constant strings have independent mutable storage | 2 / 2 ✅ |
| 11 / 2.2, 6.1 | argv/constant_actions.cpp | constant actions support scalar and optional builtin receivers | 32 / 32 ✅ |
| 11 / 2.2, 6.1, 11.1 | span/metadata_bytes.cpp | constant text preserves embedded nul in independent optional storage | 3 / 3 ✅ |
| 12 / 6.3 | argv/counters.cpp | counter aliases execute increment and reset in order | 3 / 3 ✅ |
| 12 / 6.3, 11.2 | argv/counters.cpp | counter overflow is checked before each increment | 32 / 32 ✅ |
| 12 / 6.3 | argv/counters.cpp | signed counter constants may be negative | 1 / 1 ✅ |
| 12 / 2.4, 6.3 | argv/counters.cpp | counter initializer executes before reset and increment | 1 / 1 ✅ |
| 12 / 4.2, 6.3 | argv/counters.cpp | counter groups continue through flags until a value-taking name | 4 / 4 ✅ |
| 13 / 6.1, 6.5 | argv/repeat_policy.cpp | repeat policy is shared by aliases | 2 / 2 ✅ |
| 13 / 6.5 | argv/repeat_policy.cpp | field policy overrides global repeat policy | 1 / 1 ✅ |
| 13 / 6.5 | argv/repeat_policy.cpp | repeat policy resolves global and field settings | 6 / 6 ✅ |
| 13 / 6.1–6.2 | argv/repeat_policy.cpp | repeat rejection applies to scalar optional and Boolean receivers | 4 / 4 ✅ |
| 13 / 6.5 | argv/repeat_policy.cpp | repeat rejection excludes counter and collection accumulation | 1 / 1 ✅ |
| 13 / 5.1, 6.1 | argv/repeat_policy.cpp | repeat policy does not hide an invalid first occurrence | 1 / 1 ✅ |
| 13 / 3.3 | argv/negative_names.cpp | negative names are generated only when enabled | 3 / 3 ✅ |
| 13 / 3.3 | argv/negative_names.cpp | field negative names override global policy | 1 / 1 ✅ |
| 13 / 3.3, 6.5 | argv/negative_names.cpp | negative name policy resolves global and field settings | 6 / 6 ✅ |
| 13 / 3.3 | argv/negative_names.cpp | negative generation keeps explicit aliases without guessing actions | 4 / 4 ✅ |
| 13 / 3.3, 6.1–6.2 | argv/negative_names.cpp | generated opposite names share repetition policy | 4 / 4 ✅ |
| 13 / 4.1–4.2, 6.1, 11.2 | argv/diagnostic_order.cpp | value availability precedes repetition and repetition precedes conversion | 10 / 10 ✅ |
| 13 / 6.1, 11.2 | argv/diagnostic_order.cpp | constant syntax errors precede repetition rejection | 6 / 6 ✅ |
| 14 / 9.1 | argv/separator.cpp | separator disables option recognition | 2 / 2 ✅ |
| 14 / 9.1 | argv/separator.cpp | separator preserves allocation conversion and requiredness | 3 / 3 ✅ |
| 14 / 4.1–4.2, 9.1 | argv/separator.cpp | named value can consume separator without disabling recognition | 3 / 3 ✅ |
| 14 / 9.1–9.2 | argv/separator.cpp | separator does not switch collection receivers | 1 / 1 ✅ |
| 15 / 9.2–9.3 | argv/remainder.cpp | remainder captures without interpreting tokens | 4 / 4 ✅ |
| 15 / 9.3 | argv/remainder.cpp | raw capture preserves empty long and malformed-looking values | 2 / 2 ✅ |
| 15 / 9.2–9.3 | argv/remainder.cpp | raw activation follows the positional prefix not a delimiter | 2 / 2 ✅ |
| 15 / 2.2, 11.1 | argv/remainder.cpp | raw strings survive input destruction | 1 / 1 ✅ |
| 15 / 9.1–9.3, 11.1 | span/modes.cpp | span separator and raw mode agree with argv | 4 / 4 ✅ |
| 15 / 2.2, 9.3, 11.1 | span/modes.cpp | span remainder preserves embedded nul and owns its text | 1 / 1 ✅ |
| 16 / 10 | argv/help_order.cpp | help terminates before missing checks and later errors | 1 / 1 ✅ |
| 16 / 10 | argv/help_order.cpp | earlier input error is not hidden by help | 1 / 1 ✅ |
| 16 / 4.2, 10 | argv/help_order.cpp | help is recognized in short groups in input order | 3 / 3 ✅ |
| 16 / 5.1, 10 | argv/help_order.cpp | help cannot rescue earlier conversion errors | 2 / 2 ✅ |
| 16 / 2.4, 10 | argv/help_order.cpp | help runs initializers once before returning | 1 / 1 ✅ |
| 16 / 3.4, 10 | argv/help_content.cpp | root help describes names actions labels and descriptions | 1 / 1 ✅ |
| 16 / 10 | argv/help_content.cpp | help distinguishes requiredness and collection repeatability | 3 / 3 ✅ |
| 16 / 10, 11.1 | argv/help_content.cpp | help text survives result and input destruction | 2 / 2 ✅ |
| 16 / 3.4, 5.4, 10 | argv/help_content.cpp | help describes enum choices and labels only value-taking aliases | 1 / 1 ✅ |
| 16 / 10 | argv/builtin_settings.cpp | help settings replace rather than extend names | 6 / 6 ✅ |
| 16 / 10 | argv/builtin_settings.cpp | disabled help names may be used by user fields | 2 / 2 ✅ |
| 16 / 10 | argv/builtin_settings.cpp | version enablement distinguishes missing and empty text | 3 / 3 ✅ |
| 16 / 10 | argv/builtin_settings.cpp | custom version aliases replace default names | 3 / 3 ✅ |
| 16 / 10 | argv/builtin_settings.cpp | first terminal request determines the outcome | 3 / 3 ✅ |
| 16 / 2.4, 10 | argv/builtin_settings.cpp | version initialization precedes requests | 1 / 1 ✅ |
| 16 / 10, 11.1 | argv/builtin_settings.cpp | version text has static immutable storage | 2 / 2 ✅ |
| 16 / 4.2, 10, 11.2 | argv/builtin_settings.cpp | terminal long names reject attached values before returning | 8 / 8 ✅ |
| 16 / 4.1, 10 | argv/terminal_modes.cpp | terminal spellings may be ordinary named values | 2 / 2 ✅ |
| 16 / 9.1–9.3, 10 | argv/terminal_modes.cpp | separator and raw capture suppress terminal recognition | 3 / 3 ✅ |
| 16 / 6.1, 6.3, 10 | argv/terminal_modes.cpp | terminal requests do not mask repetition or overflow errors | 2 / 2 ✅ |
| 16 / 10, 11.1 | span/outcomes.cpp | span help has the same content and independent input lifetime | 2 / 2 ✅ |
| 16 / 10, 11.1 | span/outcomes.cpp | span version views static application text | 2 / 2 ✅ |
| 16 / 10, 11.2 | span/outcomes.cpp | span terminal requests do not hide earlier errors | 2 / 2 ✅ |
| 16 / 10, 11.1 | span/metadata_bytes.cpp | version text preserves embedded nul in static storage | 3 / 3 ✅ |
| 16 / 10, 11.1 | span/metadata_bytes.cpp | long version text outlives settings input and result | 1 / 1 ✅ |
| 17 / 8.1 | argv/commands_selection.cpp | command selection uses canonical names and aliases | 4 / 4 ✅ |
| 17 / 3.2, 8.1 | argv/commands_selection.cpp | command aliases replace inferred names unless explicitly included | 6 / 6 ✅ |
| 17 / 4.1, 8.2 | argv/commands_selection.cpp | selection follows the required positional prefix | 4 / 4 ✅ |
| 17 / 8.1 | argv/commands_selection.cpp | required command is not implicitly selected | 2 / 2 ✅ |
| 17 / 8.1 | argv/commands_selection.cpp | optional selection still rejects unknown commands | 1 / 1 ✅ |
| 17 / 5.1, 8.1–8.2 | argv/commands_selection.cpp | parent conversion failure does not search for a command | 1 / 1 ✅ |
| 17 / 8.2 | argv/commands_scope.cpp | command selection switches option namespace | 2 / 2 ✅ |
| 17 / 8.1–8.2 | argv/commands_scope.cpp | command scope has no parent or future-child fallback | 3 / 3 ✅ |
| 17 / 8.1–8.2 | argv/commands_nested.cpp | nested commands share the input cursor | 1 / 1 ✅ |
| 17 / 11.2 | argv/commands_nested.cpp | nested conversion error uses original argv index | 1 / 1 ✅ |
| 17 / 2.3, 8.1–8.2 | argv/commands_nested.cpp | requiredness is checked only along the selected command path | 4 / 4 ✅ |
| 17 / 2.4, 8.1 | argv/commands_initialization.cpp | newly selected child initializes once and resets active storage | 1 / 1 ✅ |
| 17 / 2.4, 8.1 | argv/commands_initialization.cpp | unselected monostate does not initialize a child | 1 / 1 ✅ |
| 17 / 8.1, 11.3 | argv/commands_initialization.cpp | selected child initializer exceptions propagate | 1 / 1 ✅ |
| 17 / 2.4, 8.1 | argv/commands_lifetime.cpp | selected first alternative reuses initialized storage | 2 / 2 ✅ |
| 17 / 2.4, 8.1 | argv/commands_lifetime.cpp | selecting a different alternative initializes and resets it once | 2 / 2 ✅ |
| 17 / 8.2, 11.2 | argv/diagnostic_order.cpp | missing child requirements precede missing parent requirements | 6 / 6 ✅ |
| 17 / 10 | argv/commands_help.cpp | child help bypasses parent missing required fields | 1 / 1 ✅ |
| 17 / 3.2, 10 | argv/commands_help.cpp | command help uses canonical paths rather than invocation aliases | 2 / 2 ✅ |
| 17 / 10 | argv/commands_help.cpp | root help returns before selecting a child | 1 / 1 ✅ |
| 17 / 10, 11.2 | argv/commands_help.cpp | immediate child error precedes parent missing required checks | 1 / 1 ✅ |
| 17 / 3.2, 10 | argv/commands_help.cpp | nested help includes the canonical ancestor path | 2 / 2 ✅ |
| 17 / 8.2 | argv/commands_modes.cpp | parent accumulation finishes when the child is selected | 1 / 1 ✅ |
| 17 / 9.1 | argv/commands_modes.cpp | separator inside a child disables recognition for its remaining input | 1 / 1 ✅ |
| 17 / 9.2–9.3 | argv/commands_modes.cpp | child remainder captures before separator recognition | 2 / 2 ✅ |
| 17 / 8.1, 9.1 | argv/commands_modes.cpp | separator cannot satisfy required command selection | 2 / 2 ✅ |
| 17 / 6.5, 8.2 | argv/commands_settings.cpp | global settings and field overrides apply inside children | 3 / 3 ✅ |
| 17 / 10 | argv/commands_settings.cpp | custom help propagates but version lookup stays at root | 4 / 4 ✅ |
| 17 / 8.1–8.2, 11.2 | span/commands.cpp | span nested commands preserve the original index base | 6 / 6 ✅ |
| 18 / 4, 6.4, 7 | argv/integration.cpp | workflow combines positional aliases and includes | 1 / 1 ✅ |
| 18 / 6.3, 8 | argv/integration.cpp | workflow combines parent options and nested commands | 1 / 1 ✅ |
| 18 / 8, 9.2–9.3 | argv/integration.cpp | workflow forwards a raw child command | 1 / 1 ✅ |
| 18 / 5.1, 6.1, 10 | argv/integration.cpp | workflow converts repeated values before terminal requests | 2 / 2 ✅ |

## Diagnostic and exception-boundary groups

These groups count runtime parse inputs only. Unevaluated `noexcept` expressions,
type traits, concepts and reflection-driven exception-specification checks add
no parse inputs. Template rows include every instantiated receiver type.
`noexcept/schema.cpp` has 78 expanded Catch tests, `noexcept/allocations.cpp` has
7, and `noexcept/commands.cpp` has 2; those are not the input totals below.

| Group | Passed / total |
|---|---|
| errors.cpp | 40 / 40 ✅ |
| noexcept/schema.cpp | 234 / 234 ✅ |
| noexcept/allocations.cpp | 27 / 27 ✅ |
| noexcept/commands.cpp | 8 / 8 ✅ |
| **Additional group total** | **309 / 309 ✅** |
| **Stages and additional groups** | **1688 / 1688 ✅** |

| File | Test case | Passed / total |
|---|---|---|
| errors.cpp | structured diagnostics preserve exact option messages | 18 / 18 ✅ |
| errors.cpp | structured diagnostics preserve exact positional and command messages | 18 / 18 ✅ |
| errors.cpp | structured errors expose nonthrowing metadata and defer formatting | 1 / 1 ✅ |
| errors.cpp | static diagnostic context survives input destruction | 1 / 1 ✅ |
| errors.cpp | borrowed diagnostics retain bytes independently of the input view array | 1 / 1 ✅ |
| errors.cpp | borrowed diagnostics preserve embedded nul bytes | 1 / 1 ✅ |
| noexcept/schema.cpp | empty schemas are nothrow parseable | 2 / 2 ✅ |
| noexcept/schema.cpp | builtin scalar schemas are nothrow parseable | 32 / 32 ✅ |
| noexcept/schema.cpp | optional builtin scalar schemas are nothrow parseable | 64 / 64 ✅ |
| noexcept/schema.cpp | named flags with negative names are nothrow parseable | 12 / 12 ✅ |
| noexcept/schema.cpp | counter reset increment and constant actions are nothrow parseable | 4 / 4 ✅ |
| noexcept/schema.cpp | numeric and enum constant-only schemas are nothrow parseable | 32 / 32 ✅ |
| noexcept/schema.cpp | nothrow default member initializers retain a nothrow specification | 2 / 2 ✅ |
| noexcept/schema.cpp | required nested commands are nothrow when every child is nothrow | 2 / 2 ✅ |
| noexcept/schema.cpp | optional nested commands are nothrow when every child is nothrow | 4 / 4 ✅ |
| noexcept/schema.cpp | help version and repetition settings preserve nothrow parsing | 10 / 10 ✅ |
| noexcept/schema.cpp | root version settings do not reserve child option names during noexcept analysis | 4 / 4 ✅ |
| noexcept/schema.cpp | deleted whole aggregate assignment does not prevent nothrow parsing | 2 / 2 ✅ |
| noexcept/schema.cpp | copy fallback during whole result movement remains nothrow | 2 / 2 ✅ |
| noexcept/schema.cpp | string scalar and optional schemas are potentially throwing | 4 / 4 ✅ |
| noexcept/schema.cpp | positional vectors are potentially throwing | 6 / 6 ✅ |
| noexcept/schema.cpp | named vectors are potentially throwing | 4 / 4 ✅ |
| noexcept/schema.cpp | raw remainder strings are potentially throwing | 2 / 2 ✅ |
| noexcept/schema.cpp | constant-only string schemas remain potentially throwing | 4 / 4 ✅ |
| noexcept/schema.cpp | potentially throwing int initialization makes parsing potentially throwing | 2 / 2 ✅ |
| noexcept/schema.cpp | initialization exceptions propagate before ordinary help and version outcomes | 6 / 6 ✅ |
| noexcept/schema.cpp | counter initialization exceptions propagate before reset | 6 / 6 ✅ |
| noexcept/schema.cpp | later required children affect noexcept even when unselected | 6 / 6 ✅ |
| noexcept/schema.cpp | later optional children affect noexcept even with monostate initially active | 6 / 6 ✅ |
| noexcept/schema.cpp | nested throwing children affect noexcept without throwing at root construction | 6 / 6 ✅ |
| noexcept/schema.cpp | unused allocating children still make parsing potentially throwing | 8 / 8 ✅ |
| noexcept/schema.cpp | potentially throwing aggregate destruction prevents nothrow parsing | 2 / 2 ✅ |
| noexcept/allocations.cpp | parser error construction survives allocation failure | 10 / 10 ✅ |
| noexcept/allocations.cpp | terminal requests and nested scalar results survive allocation failure | 6 / 6 ✅ |
| noexcept/allocations.cpp | string conversion allocation failures propagate | 4 / 4 ✅ |
| noexcept/allocations.cpp | collection insertion allocation failures propagate | 2 / 2 ✅ |
| noexcept/allocations.cpp | raw capture allocation failures propagate | 2 / 2 ✅ |
| noexcept/allocations.cpp | constant string allocation failures propagate | 2 / 2 ✅ |
| noexcept/allocations.cpp | diagnostic formatting allocation failures occur outside parsing | 1 / 1 ✅ |
| noexcept/commands.cpp | reset handles valueless command storage left by a nonthrowing initializer | 0 / 0 ✅ |
| noexcept/commands.cpp | valueless command storage does not prevent terminal or error outcomes | 8 / 8 ✅ |

The reset-only command case exercises `reset_fields`, not `parse`. Diagnostic
formatting fault injection counts its initial parse once, not subsequent
`to_string()` calls.

## Platform-dependent counts

The extra-precision `long double` argv/span pair is counted for the current platform.
The case explicitly skips on platforms where `long double` has no more precision
than `double`; those two inputs must not be recorded as passing there.

Floating-point boundary tests cover both overloads and all three floating types.
Underflow and overflow follow `std::from_chars`; subnormal acceptance is checked
against the standard library's conversion capability for the receiving type.
All three types have subnormal support in the recorded environment. The boundary
row counts `(6 + 8 + 4 + 5 × 3 + 3 × 3) × 3 × 2 = 252` inputs; the halfway row
counts `(2 × 3 + 3) × 3 × 2 = 54`.

## Contract boundaries

The staged diagnostic matrix checks the error outcome, agreed category,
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
- Preserve embedded NUL bytes in enum aliases, constant strings and version text.

Unsigned leading `+` tests carry the `[provisional]` tag: they protect the current
agreed behavior, while the final policy remains open in [`todo.md`](../../todo.md).

Exact valid `argc`/`argv` preconditions and invalid-input error representation
still need agreement; these cases do not invent that contract.

Declaration validation and inferred metadata remain covered by the existing
schema, argument and compile-only suites outside this runtime registry.
