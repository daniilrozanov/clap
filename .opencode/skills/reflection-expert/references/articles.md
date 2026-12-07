# Barry Revzin: curated reflection articles

Research snapshot: **2026-12-07**. Discovered through the author's
[archive](https://brevzin.github.io/archives/); the linked article bodies were
read for these summaries, not inferred from search snippets.
Dates below are publication dates; the live pages sometimes contain later
updates. These are explanations and experiments, not normative specifications
or a GCC feature-support matrix.

## C++26 techniques

1. **2025-06-26 — [Reflecting JSON into C++ Objects](https://brevzin.github.io/c++/2025/06/26/json-reflection/).**
   Builds aggregate types and initialized objects from parsed JSON using
   `data_member_spec`, `define_aggregate`, layered `reflect_constant`, and
   `substitute`; useful for understanding value-driven type synthesis and
   canonical template specializations. The Boost.JSON parser is explicitly
   hypothetical constexpr exposition, not a working library claim; the page
   links separate implementations and reports the June 2025 reflection adoptions.

2. **2026-03-02 — [Behold the power of `meta::substitute`](https://brevzin.github.io/c++/2026/03/02/power-of-substitute/).**
   Shows how ordinary consteval functions can select variable/function template
   specializations with `substitute` and recover known-shaped values or function
   pointers with `extract`, culminating in compile-time format parsing and
   runtime dispatch. Especially useful when a function parameter cannot be
   spliced directly; its concluding constexpr-parameter and `consteval mutable`
   sketches are hypothetical extensions, not C++26 facilities.

3. **2025-08-02 — [A Library Approach to Constant Template Parameters](https://brevzin.github.io/c++/2025/08/02/ctp-reflection/).**
   Develops serialization/deserialization into scalar reflection packs and
   static objects, exposing non-structural values through a structural reference
   wrapper; useful for reasoning about template-argument equivalence, identity,
   and storage lifetime. This is the author's `ctp` library design, not general
   language support for class template arguments; allocating targets may become
   views, and the page explicitly identifies variant-visitation limitations and
   a nonstandard `string_literal_from` experiment.

4. **2025-06-09 — [Type-based vs Value-based Reflection](https://brevzin.github.io/c++/2025/06/09/reflection-ts/).**
   Reimplements part of the historical Reflection TS over value-based
   reflection and compares structural-type detection in both models, showing
   why ordinary functions, loops, and short-circuit evaluation replace much
   template machinery. Use it to distinguish reflection-domain computation
   from splicing and instantiation; `reflexpr`, `std::reflect`, and several
   convenience helpers in the comparison are not the C++26 API.

5. **2025-05-02 — [Implementing a Struct of Arrays](https://brevzin.github.io/c++/2025/05/02/soa/).**
   Derives pointer/reference aggregate layouts from reflected members and uses
   expansion, static storage, and annotations to implement a small SoA vector
   with proxy references. Useful for separating generated data layout from
   handwritten behavior, but the example deliberately omits production
   exception safety and uses helpers such as `nsdms` and `expand_all`.

6. **2024-09-30 — [Code Generation in Rust vs C++26](https://brevzin.github.io/c++/2024/09/30/annotations/).**
   Contrasts Rust derive-token processing with typed C++ annotation values,
   implementing debug formatting and JSON renaming/conditional omission by
   introspection rather than arbitrary code injection. Useful for annotation
   library design and specialization-conflict analysis; historical helper
   spellings such as two-argument `annotations_of`, `has_annotation`, and
   `annotation_of<T>` must be checked against P3394R4 or implemented as helpers.

7. **2025-03-12 — [Polymorphic, Defaulted Equality](https://brevzin.github.io/c++/2025/03/12/polymorphic-equals/).**
   Explains how defaulted equality compares base subobjects as well as members,
   which can recurse through virtual equality, then uses reflection to express
   genuinely member-only comparison. Useful when choosing between
   `nonstatic_data_members_of` and `subobjects_of`, not as a recommendation to
   silently omit bases from generic equality.

## Beyond-C++26 injection experiments

8. **2026-09-14 — [Push-based vs Pull-based Customization](https://brevzin.github.io/c++/2026/09/14/push-vs-pull/).**
   Traces partial-specialization ambiguity, injection timing, and
   point-of-instantiation failures for formatting and structured bindings,
   motivating a combination of pushed specialization shapes and pulled data.
   Useful for rejecting seemingly general customization schemes; completion
   callbacks, token sequences, and universal-template-parameter sketches are
   proposed/prototype facilities, not baseline C++26 reflection.

9. **2026-10-14 — [Generating Operator Functions](https://brevzin.github.io/c++/2026/10/14/push-vs-pull-ii/).**
   Demonstrates why global annotation-constrained operators can disappear under
   ordinary lookup and ADL, then explores injecting enum bitmask operators into
   their associated namespace and generating equality. Useful for identifying
   lookup-sensitive designs; the injection and declaration-macro solutions rely
   on P4380-era prototypes, whereas explicit `using` declarations and C macros
   are the illustrated existing-language workarounds.
