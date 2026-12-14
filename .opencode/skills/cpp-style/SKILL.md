---
name: cpp-style
description: Read before writing, modifying or reviewing any C++ code — redundancy (the rule we care most about), files, errors and defense, logging, naming, words, templates, API preferences.
---

# clap C++ Coding Style

## Redundancy Is a Defect

This is the convention we care most about. Treat redundant code as a defect:
it actively misleads — every guard implies the guarded state can occur, every
branch implies it can be taken, every parameter implies a caller needs it.
When that implication is false, the reader wastes time defending against
ghosts.

- **Every branch must be reachable.** Before adding a guard or fallback,
  prove the state can actually occur by constructing the input that hits it;
  write it only then.
- **Add generality on demand.** Introduce parameters, options, hooks, and
  abstraction layers when the second real caller arrives.
- **Keep one way to do each thing.** Migrate all callers to the replacement
  and delete the old path in the same change.
- **Re-read after every change.** Edits leave residue: conditions that
  became constant, variables read once, branches that now collapse,
  `else` after `return`, a helper with one remaining caller. Fold them
  before you're done — simplification that removes a concept beats one
  that merely shortens lines.
- **Delete dead code; Git history is the archive.**
- **One behavior difference is one options field.** Select two behaviors of
  the same logic with a boolean in an options struct
  (`SemanticsOptions{.all_files = true}`), keeping subclasses, dummy
  collaborators, and parallel code paths unnecessary.
- **Cross-cutting invariants get a single writer.** Accounting, budgets,
  ownership and visibility guarantees live in one type whose methods are the
  only transitions and whose doc comment lists the invariants; before coding,
  grep every site the invariant touches and funnel them through one helper
  so a missing site is discoverable. Per-site patches fall behind a
  reviewer who re-derives the invariant from the whole diff.

## Files & Organization

- Before fixing a dependency problem, verify that the requirement creating that
  dependency is real and approved.
- File names are `snake_case`.
- File-local helpers: a single one is static; a cluster of them goes in one anonymous namespace.

## Data & Types

- `struct` by default, even for types with methods. Use `class` only when a real
  invariant needs private access.
- `enum class` with an explicit underlying type (e.g. `: std::uint8_t`);
  document each enumerator with `///` when its meaning benefits from explanation.
- Prefer designated initializers (`{.field = value}`) for aggregate
  construction.
- West const: write `const T&`.
- A class lays out its public members first, then its private member
  functions under one `private:`, then its data members under a second
  `private:` — functions and fields stay in separate blocks. Data members
  stand one blank line apart, each one's comment on the lines above it.

## Errors, Exceptions & Defense

- The project throws exceptions exclusively, only at compile time, within
  consteval functions and methods, to indicate the exact build failure.
- Fallible operations return `std::expected<T, E>` with `E` =
  `std::string` or `std::error_code`;

  ## Error Handling (control flow)

- Scope an error variable with an `if` init-statement when its lifetime
  ends with the `if`: `if (auto result = foo(); !result.has_value())`.
- A type with `operator bool` works directly in the condition:
  `if (auto err = foo())`.
- When the success path needs the variable, declare it as a plain local
  and return early on the error, keeping the success path flat rather than
  forcing an `else` through an init-statement.

## Declarations

- Never declare arrays inside range based for loop. Declare it before loop.
- Use range-based loops over C++26 `std::views::indices(end)` instead of
  incrementing integer-counter `for` loops. For nonzero starts, compose with
  `std::views::drop(first)`; for descending indices, compose with
  `std::views::reverse`. Include `<ranges>` directly where used.

## Naming Conventions

- **Variables, member fields, function names, class names**: `snake_case`. Class member fields use the bare name: `field`, rather than `field_` or `m_field`.
- **Do not repeat context in names.** An enclosing namespace, class, or owning
  file already supplies the subject. Name members and supporting entities by
  their role; omit prefixes and suffixes that merely repeat that subject.
  This applies to types, functions, fields, constants, and nested namespaces.
  The entity that is itself a file's subject may share the file's name.
