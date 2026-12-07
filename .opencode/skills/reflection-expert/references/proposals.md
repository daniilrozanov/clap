# WG21 primary-source catalog

Research/status snapshot: **2026-12-07**. Revision dates are the document
headers, not dates inferred from citations (some papers cite P2996R13 with a
different date). Entries deliberately pin the revision read; they do not
implicitly mean “latest.”

P2996R13 is a baseline, not the entire current reflection contract: companion
papers and subsequent defect reports matter. Adoption into a working draft,
publication as an ISO standard, and implementation in the project's GCC are
three different claims; verify the latter with a probe when needed.

## Baseline and companions

The five June 2025 entries below were reported adopted for C++26 in Barry's
[2025-06-26 first-hand account](https://brevzin.github.io/c++/2025/06/26/json-reflection/).
Their paper wording is the design baseline being summarized, not a claim that
every prose example is executable or that there have been no later changes.

1. **[P2996R13 — Reflection for C++26](https://wg21.link/p2996r13) — 2025-06-20.**
   Defines the opaque scalar `std::meta::info`, `^^`, splicing, member/access
   queries, `substitute`, `reflect_constant`, `extract`, and limited aggregate
   generation; use its equality, template-argument, evaluation-context, and
   injected-declaration wording to resolve identity and instantiation questions.
   Repository-root `P2996R13.md` is a local reading copy, while its consteval-only
   type model must now be read alongside the P4101R1 defect report below.

2. **[P1306R5 — Expansion Statements](https://wg21.link/p1306r5) — 2025-06-20.**
   Specifies `template for` repetition over expression lists, ranges, and
   destructurable objects, with real enclosing-function control flow rather than
   lambda callbacks. Useful for knowing what gets instantiated versus merely
   evaluated: inspect the final wording's static constexpr range requirements,
   and do not assume a transient allocating reflection vector can be used
   directly as the expansion initializer.

3. **[P3394R4 — Annotations for Reflection](https://wg21.link/p3394r4) — 2025-06-19.**
   Adds typed constant annotations, distinct annotation identity/underlying
   constants, accumulation rules, and `annotations_of_with_type`; use it for
   annotation placement, ordering, duplicate handling, and extraction questions.
   R4 separates annotations from attributes within each `[[...]]`, and earlier
   programmatic `annotate` and two-argument `annotations_of` designs are not its
   API.

4. **[P3491R3 — `define_static_{string,object,array}`](https://wg21.link/p3491r3) — 2025-06-20.**
   Provides static-storage promotion plus the merged P3617R0
   `reflect_constant_{array,string}` layer, including structural-element
   requirements, empty-range handling, and potentially non-unique objects.
   Use the wording rather than its older exposition for exact character-type
   support, template-argument equivalence, and pointer-comparison limitations;
   this is not general non-transient constexpr allocation.

5. **[P3293R3 — Splicing a base class subobject](https://wg21.link/p3293r3) — 2025-06-19.**
   Extends member-access splicing to direct base relationships and supplies
   `subobjects_of` (bases followed by non-static data members) and the related
   accessibility query. Useful for preserving cv/ref semantics in generic
   subobject traversal; R3 explicitly drops pointer-to-base-subobject support
   and does not add reflection of array-element subobjects.

6. **[P3560R2 — Error Handling in Reflection](https://wg21.link/p3560r2) — 2025-06-17.**
   Changes specified reflection failures to recoverable `std::meta::exception`
   with message, originating function, and source-location information, while
   leaving `define_aggregate` unrecoverable. Useful for distinguishing a
   catchable reflection failure from mandates, invalid syntax, and failures
   during instantiation outside the immediate context; Barry's same adoption
   account lists this companion too.

## Immediate evaluation and later corrections

7. **[P2564R3 — `consteval` needs to propagate up](https://wg21.link/p2564r3) — 2022-11-11; adopted for C++23 ([status](https://wg21.link/p2564/status): plenary approval 2022-11-12, draft integration 2022-11-24).**
   Introduces immediate escalation for specified lambdas, defaulted special
   members, and constexpr template specializations so ordinary algorithms can
   participate in immediate computation. Useful for diagnosing why a callable
   becomes immediate and why its address cannot escape; read the actual
   enumerated wording rather than generalizing the prose to every constexpr
   function (P2996R13 and P4101R1 build on this machinery).

8. **[P3603R0 — Consteval-only Values and Consteval Variables](https://wg21.link/p3603r0) — 2025-03-13; historical.**
   Proposes explicit consteval variables and value-based escalation, motivated
   by constexpr dispatch tables containing immediate-function pointers; useful
   for understanding the variant-visitation problem, not as available C++26
   syntax. The [status record](https://wg21.link/p3603/status) identifies a later
   R1 and marks the paper superseded by P4101 on **2026-03-16**; R0's mutable
   variables and allocation discussion is explicitly future exploration.

9. **[P4101R1 — Consteval-only Values for C++26](https://wg21.link/p4101r1) — 2026-06-12; adopted defect report.**
   Replaces the consteval-only type model with a value/immediate-object model
   to resolve incomplete-type problems, permit appropriate immediate dispatch
   tables, and treat the null reflection differently from non-null reflections.
   The [status record](https://wg21.link/p4101/status) records plenary approval
   on **2026-06-12** and draft integration on **2026-07-15**; explicit
   `consteval` variables and consteval-only allocation are excluded, and GCC
   implementation of these changes must be checked rather than inferred.

## Extensions, not baseline facilities

10. **[P3380R1 — Extending support for class types as non-type template parameters](https://wg21.link/p3380r1) — 2024-12-04; proposal, not C++26 adoption.**
    Develops custom serialization, normalization, and deserialization via
    reflections to extend template-argument equivalence while preventing ODR
    inconsistencies; useful for reasoning about identity versus equal contents
    and why views/references differ from owning containers. Its
    [status record](https://wg21.link/p3380/status) remains open, labeled C++29
    and needing revision after no LEWG consensus on **2025-02-12**; its
    serializer APIs and historical `reflect_value` spelling are not baseline
    C++26 facilities.

11. **[P4380R0 — Token Sequence Injection](https://wg21.link/p4380r0) — 2026-09-22; exploratory proposal/prototype.**
    Follows P3294R2 with worked token-sequence injection, annotation callbacks,
    declaration cloning, and declaration/expression macro examples in the
    author's experimental Clang fork. Useful for evaluating what arbitrary
    generation could solve beyond `define_aggregate`, but its examples and
    implementation are not evidence of standard adoption or GCC availability;
    the [status record](https://wg21.link/p4380/status) now lists R1 (announced
    **2026-10-26**) and remains open under SG7/C++29, so this R0 reading is
    historical, not the latest revision.

## Reading traps

- P2996's revision history documents `^` becoming `^^`, `define_class` becoming
  `define_aggregate`, and `reflect_value`/`value_of` becoming
  `reflect_constant`/`constant_of`; do not mechanically copy older examples.
- `substitute` consumes **reflections of template arguments**: to pass an
  `info` itself as a scalar argument, add a layer with `reflect_constant`.
  Substitution success does not prove all downstream instantiations succeed.
- A reflection of an entity, its object, and its constant value are not
  interchangeable. Same spelling is not identity; enum aliases with equal
  values still need separate entity/value analysis.
- Check amended wording, not just motivating examples: even the baseline
  papers contain older examples with missing access contexts or allocating
  expansion initializers.
