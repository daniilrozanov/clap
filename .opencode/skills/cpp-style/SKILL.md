---
name: cpp-style
description: Read before writing, modifying or reviewing any C++ code — redundancy (the rule we care most about), files, errors and defense, logging, naming, words, templates, API preferences.
---

# clap C++ Coding Style

## Redundancy Is a Defect

This is the convention we care most about. Redundant code is not a style
nit — it actively misleads: every guard implies the guarded state can
occur, every branch implies it can be taken, every parameter implies a
caller needs it. When that implication is false, the reader wastes time
defending against ghosts.

- **Every branch must be reachable.** Before adding a guard or fallback,
  prove the state can actually occur — construct the input that hits it.
  If you can't, don't write it.
- **No speculative generality.** No parameters, options, hooks, or
  abstraction layers for hypothetical future callers. Add them when the
  second real caller arrives.
- **One way to do each thing.** Don't leave an old path alive next to its
  replacement "just in case" — migrate all callers and delete it in the
  same change.
- **Re-read after every change.** Edits leave residue: conditions that
  became constant, variables read once, branches that now collapse,
  `else` after `return`, a helper with one remaining caller. Fold them
  before you're done — simplification that removes a concept beats one
  that merely shortens lines.
- **Delete, don't comment out.** Git history is the archive.
- **One behavior difference is one options field.** Two behaviors of the
  same logic are selected by a boolean in an options struct
  (`SemanticsOptions{.all_files = true}`), not by a subclass, a dummy
  collaborator, or a parallel code path.
- **Cross-cutting invariants get a single writer.** Accounting, budgets,
  ownership and visibility guarantees live in one type whose methods are the
  only transitions and whose doc comment lists the invariants; before coding,
  grep every site the invariant touches and funnel them through one helper
  so a missing site is discoverable. Per-site patches never catch up with a
  reviewer who re-derives the invariant from the whole diff.

## Files & Organization

- File names are `snake_case`.
- File-local helpers: a single one is static; a cluster of them goes in one anonymous namespace.

## Data & Types

- `struct` by default, even for types with methods. `class` only when
  there is a real invariant that private access protects.
- `enum class` with an explicit underlying type (e.g. `: std::uint8_t`);
  document each enumerator with `///` when its meaning is not obvious.
- Prefer designated initializers (`{.field = value}`) for aggregate
  construction.
- West const: `const T&`, never `T const&`.
- A class lays out its public members first, then its private member
  functions under one `private:`, then its data members under a second
  `private:` — functions and fields never interleave. Data members stand
  one blank line apart, each one's comment on the lines above it, never
  trailing it.

## Errors, Exceptions & Defense

- The project do not throws any exception at runtime. The only exception
  is allowed is compile-time exceptions within consteval functions and methods
  to indicate the exact build failure.
- Fallible operations return `std::expected<T, E>` with `E` =
  `std::string` or `std::error_code`;

  ## Error Handling (control flow)

- Scope an error variable with an `if` init-statement when nothing after
  the `if` needs it: `if (auto result = foo(); !result.has_value())`.
- A type with `operator bool` needs no condition: `if (auto err = foo())`,
  never `if (auto err = foo(); err)`.
- When the success path needs the variable, declare it as a plain local
  and return early on the error — never an init-statement that forces the
  success path into an `else`.

## Naming Conventions

- **Variables, member fields, function names, class names**: `snake_case`. Class member fields do NOT use any special suffix/prefix (no trailing `_`, no `m_` prefix).
- **A file-local type is named by its role in the file**, without the
  words of the file's own subject: in an anonymous namespace,
  `parse_arrangement_helper` in `parse.h` is `arrangement_helper`. A type that is the file's subject itself keeps
  its name (`parse` in `parse.h`).
