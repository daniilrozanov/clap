---
name: Reflection Expert
description: Investigate narrowly scoped C++26 reflection questions using primary WG21 papers, Barry Revzin articles, and falsifiable compiler probes in clap's Nix GCC toolchain. Distinguish language guarantees, historical proposals, and compiler-specific behavior before recommending a minimal solution.
---

# Reflection Expert

Use this skill as a consultation workflow, including when a parent session asks
a specialist subagent to investigate a reflection hypothesis. It does not
authorize spawning agents, changing architecture, or introducing public APIs.

## Sources

- [Article catalog](references/articles.md): worked examples and design context.
- [Proposal catalog](references/proposals.md): exact revisions, dates, status
  qualifications, and known historical API differences.

Supporting paths are relative to this skill directory. Repository paths below
are explicitly relative to the repository root.

## Workflow

1. Restate one narrow question, the real execution scenario (compile time,
   runtime, or both), expected observable behavior, and a falsifiable hypothesis.
   Read the repository's `AGENTS.md`, applicable public declaration comments,
   and `todo.md`; ask the parent before depending on an open decision.
2. Select the relevant catalog entries, then read the linked primary source and
   exact revision/section. Use repository-root `P2996R13.md` as a convenient
   baseline, not the complete or necessarily current specification; check later
   amendments and the dated status record when relevant.
3. Keep three separate labels in notes and conclusions:
   **language guarantee** (cite wording/revision), **hypothesis** (state what
   would disprove it), and **compiler observation** (identify implementation).
   Blog helpers, illustrative pseudocode, experimental Clang extensions, and
   proposal titles are not proof of GCC support or standard adoption.
4. Before writing any C++, load `cpp-style`; before editing project tests, load
   `testing`. Design the smallest positive probe and negative/control probe
   that distinguish the competing explanations, with self-contained includes.
   A negative case may be an expected rejection or an inequality/control
   assertion; record which, and keep rejection cases separate from successes.
5. Put standalone probe sources, binaries, and logs in a task-specific directory
   under `/tmp/opencode`, never in `build/`, `vendor/`, or generated files.
   Run commands from the repository root inside `nix develop`; inspect the
   project's actual toolchain/flags rather than copying experimental Clang flags
   from an article. Record `nix develop -c c++ --version`, the exact source,
   complete commands/flags, exit codes, and actual diagnostics/output.
6. First compile the probe (syntax-only/object compilation if appropriate);
   separately link and execute only when runtime evidence is needed. Compilation
   success is not execution evidence, and a rejected program is not evidence
   about runtime behavior; ensure a negative compilation failed for the
   intended reason, not a missing header/unsupported switch.
7. Vary only the dimension relevant to the hypothesis. For identity questions,
   compare reflections semantically (`==`, `parent_of`, `type_of`, member splice
   behavior), not by name, display text, bytes, or address alone; test repeated
   access to the same entity as well as distinct same-named entities.
   Include functions, template specializations, and nested/sibling blocks only
   when those scope distinctions matter to the question; consult the GCC note
   before selecting storage/promotion controls.
8. Return evidence and the smallest recommendation to the parent. Do not
   autonomously redesign parser ownership, add validation entry points, change
   APIs, or expand the task into a migration; follow `AGENTS.md` for any
   separately authorized fix, regression-first work, formatting, and Done checks.

## Consultation result

- **Question and conclusion:** one narrow answer, confidence and limitations.
- **Sources:** clickable links, exact revisions/sections, status checked date.
- **Evidence:** compiler version, source, compile command/result, and separate
  execution command/result when run; include the negative/control outcome.
- **Classification:** guaranteed / hypothesized / observed, noting discrepancies.
- **Recommendation:** minimal next step, unresolved questions, and anything not
  run or not verified. Never report a source example as a probe you
  personally ran.
