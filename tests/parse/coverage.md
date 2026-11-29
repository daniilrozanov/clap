# Parse runtime coverage

This registry describes the tests actually present, not complete conformance.
The final column counts individual inputs, including every template
specialization, as passed / total. Disabled tests count as zero passed.
These counts do not measure coverage quality and are not CTest test counts.
Status: ✅ all passed; ❌ at least one failed; ⏸️ disabled, with the
remaining tests disabled.

| Stage / CAPABILITIES | File | Test case | Passed / total |
|---|---|---|---|
| 01 / 11.1 | argv/api_contract.cpp | argv skips executable even when it looks like help | 4 / 4 ✅ |
| 01 / 11.3 | argv/api_contract.cpp | argv input remains unchanged | 1 / 1 ✅ |
| 01 / 2.4 | argv/initialization_base.cpp | initializers run before an empty invocation returns | 1 / 1 ✅ |
| 01 / 11.3 | argv/initialization_base.cpp | initializer exceptions propagate | 1 / 1 ✅ |
| 01 / 2.3–2.4 | argv/initialization_base.cpp | initialization resets counters and raw storage | 2 / 2 ✅ |
| 01 / 11.1 | span/api_contract.cpp | empty span has no executable token | 1 / 1 ✅ |
| 02 / 7 | argv/positional_fixed.cpp | fixed positionals are assigned in order | 0 / 4 ⏸️ |
| 02 / 7, 11.2 | argv/positional_fixed.cpp | fixed positional count errors identify the input boundary | 0 / 4 ⏸️ |
| 02 / 2.2, 5.1 | argv/positional_fixed.cpp | fixed positionals preserve argument bytes | 0 / 7 ⏸️ |
| 02 / 2.2, 11.1 | argv/positional_fixed.cpp | positional strings own input | 0 / 1 ⏸️ |
| 02 / 2.4 | argv/positional_fixed.cpp | positional parsing does not require aggregate assignment | 0 / 1 ⏸️ |
| 03 / 5.1–5.2 | argv/conversion_integer.cpp | integer conversion checks both type boundaries | 0 / 40 ⏸️ |
| 03 / 5.1–5.2 | argv/conversion_integer.cpp | integers use complete decimal input | 0 / 10 ⏸️ |
| 03 / 5.2 | argv/conversion_floating.cpp | floating conversion accepts decimal notation | 0 / 36 ⏸️ |
| 03 / 5.3 | argv/conversion_boolean_char.cpp | positional bool accepts all ASCII case variants | 0 / 54 ⏸️ |
| 03 / 5.3 | argv/conversion_boolean_char.cpp | positional bool rejects other words | 0 / 8 ⏸️ |
| 03 / 2.2 | argv/conversion_boolean_char.cpp | char means exactly one byte | 0 / 6 ⏸️ |
| 03 / 4.3 | argv/lexical_negative.cpp | negative decimals route to positional receivers | 0 / 5 ⏸️ |
| 03 / 4.3 | argv/lexical_negative.cpp | negative numeric classification does not retry conversion | 0 / 2 ⏸️ |
| 03 / 2.2, 11.1 | span/text_bytes.cpp | span string preserves and owns embedded nul | 0 / 1 ⏸️ |
| 03 / 2.2 | span/text_bytes.cpp | span char accepts a nul byte | 0 / 1 ⏸️ |
| 04 / 4.1 | argv/long_values.cpp | long value forms preserve supplied text | 0 / 6 ⏸️ |
| 04 / 6.1 | argv/long_values.cpp | long aliases share last wins | 0 / 1 ⏸️ |
| 04 / 2.3, 4.1 | argv/long_values.cpp | long value errors preserve indices | 0 / 2 ⏸️ |
| 04 / 6.2 | argv/long_flags.cpp | long flags assign rather than toggle | 0 / 5 ⏸️ |
| 04 / 4.2 | argv/long_flags.cpp | long flag rejects attached value | 0 / 1 ⏸️ |
| 04 / 3.1–3.2 | argv/long_lookup.cpp | explicit long names are matched exactly | 0 / 5 ⏸️ |
| 05 / 4.2 | argv/short_options.cpp | short options accept separate and attached values | 0 / 4 ⏸️ |
| 05 / 3.2 | argv/short_options.cpp | short and long namespaces are separate | 0 / 2 ⏸️ |
| 05 / 4.1 | argv/short_options.cpp | short value requires a token | 0 / 1 ⏸️ |
| 06 / 4.2 | argv/short_groups.cpp | short groups execute actions in input order | 0 / 5 ⏸️ |
| 06 / 4.2, 11.2 | argv/short_groups.cpp | short group reports bad member at original index | 0 / 2 ⏸️ |
| 07 / 4.3 | argv/mixed_flags.cpp | flag position does not change positional order | 0 / 6 ⏸️ |
| 07 / 4.3 | argv/mixed_values.cpp | named value position does not change positional order | 0 / 6 ⏸️ |
| 07 / 4.3 | argv/mixed_values.cpp | unknown option is not positional | 0 / 1 ⏸️ |
| 08 / 2.3, 6.2 | argv/presence_named.cpp | optional named fields preserve or replace initializers | 0 / 5 ⏸️ |
| 08 / 7 | argv/positional_optional.cpp | optional positionals fill from left to right | 0 / 3 ⏸️ |
| 08 / 7 | argv/positional_optional.cpp | default does not allow positional skipping | 0 / 1 ⏸️ |
| 09 / 6.4, 7 | argv/positional_collection.cpp | positional collection preserves defaults until first element | 0 / 3 ⏸️ |
| 09 / 6.4 | argv/collections_named.cpp | named collections replace defaults then accumulate | 0 / 4 ⏸️ |
| 09 / 4.1 | argv/collections_named.cpp | named collections consume one value | 0 / 1 ⏸️ |
| 10 / 5.4 | argv/conversion_enum.cpp | enum aliases replace or retain identifiers explicitly | 0 / 5 ⏸️ |
| 10 / 5.4 | argv/conversion_enum.cpp | enum lookup is exact and not numeric | 0 / 3 ⏸️ |
| 11 / 6.1 | argv/constant_actions.cpp | constant and value aliases execute in order | 0 / 4 ⏸️ |
| 11 / 6.1 | argv/constant_actions.cpp | constant aliases are required zero-value actions | 0 / 3 ⏸️ |
| 12 / 6.3 | argv/counters.cpp | counter aliases execute increment and reset in order | 0 / 3 ⏸️ |
| 13 / 6.1, 6.5 | argv/repeat_policy.cpp | repeat policy is shared by aliases | 0 / 2 ⏸️ |
| 13 / 6.5 | argv/repeat_policy.cpp | field policy overrides global repeat policy | 0 / 1 ⏸️ |
| 13 / 3.3 | argv/negative_names.cpp | negative names are generated only when enabled | 0 / 3 ⏸️ |
| 13 / 3.3 | argv/negative_names.cpp | field negative names override global policy | 0 / 1 ⏸️ |
| 14 / 9.1 | argv/separator.cpp | separator disables option recognition | 0 / 2 ⏸️ |
| 15 / 9.2–9.3 | argv/remainder.cpp | remainder captures without interpreting tokens | 0 / 4 ⏸️ |
| 16 / 10 | argv/help_order.cpp | help terminates before missing checks and later errors | 0 / 1 ⏸️ |
| 16 / 10 | argv/help_order.cpp | earlier input error is not hidden by help | 0 / 1 ⏸️ |
| 17 / 8.1 | argv/commands_selection.cpp | command selection uses canonical names and aliases | 0 / 4 ⏸️ |
| 17 / 8.1 | argv/commands_selection.cpp | required command is not implicitly selected | 0 / 2 ⏸️ |
| 17 / 8.2 | argv/commands_scope.cpp | command selection switches option namespace | 0 / 2 ⏸️ |
| 17 / 8.1–8.2 | argv/commands_nested.cpp | nested commands share the input cursor | 0 / 1 ⏸️ |
| 17 / 11.2 | argv/commands_nested.cpp | nested conversion error uses original argv index | 0 / 1 ⏸️ |
| 17 / 10 | argv/commands_help.cpp | child help bypasses parent missing required fields | 0 / 1 ⏸️ |
| 07 / 11.2 | span/named_and_indices.cpp | span named value errors use zero-based original indices | 0 / 2 ⏸️ |

## Known gaps

This is an incomplete first tranche, not the requested complete matrix.
Not yet prepared: long-double range/precision boundaries; complete named
lookup and short syntax/error cases; output capture; initialization ordering
against nonempty input; the complete optional/collection type matrix; constant
and counter type/overflow matrices; full policy overrides; separator and raw
precedence; help content, version and terminal modes; complete nested command
initialization and help; integration workflows; and requested span files other
than `api_contract.cpp`, `text_bytes.cpp` and `named_and_indices.cpp`. Several existing files cover
only representative paths, rather than every requested section.

Compiler and CTest status does not establish behavior for disabled tests.
No tests assert unsigned leading plus, floating underflow, first-alternative
reuse/reconstruction, ambiguous error precedence, ordering among multiple
missing requirements, or invalid `argc`/`argv` preconditions. Those are blocked
on the respective decisions in `todo.md`, not on runtime implementation alone.
