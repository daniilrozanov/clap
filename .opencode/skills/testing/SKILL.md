---
name: testing
description: Read before adding, modifying, removing, or reviewing tests. Covers behavior-based coverage, minimal Catch2 test placement, the test directory layout, preserving coverage, and reporting changed or removed tests.
---

# Writing Tests

## Test Directory Layout

Paths below are relative to the repository root, not this skill directory.
Use existing ownership before introducing a new file or group:

- `tests/`
  - `CMakeLists.txt` — test registration.
  - `*.cpp` — argument metadata, schema, API, and other existing groups.
  - `api_fixture.hpp` — shared API test fixture.
  - `test_checks.hpp` — shared checks.
  - `compile/` — header/API acceptance and declaration-rejection tests.
    - `CMakeLists.txt` — compile-test registration.
    - `accept_*.cpp` — compile-time acceptance cases.
    - `fail_*.cpp` — compile-time rejection cases.
  - `parse/`
    - `builtins/` — help settings, generated text, and help precedence.
    - `commands/` — command selection, nesting, scope, and interactions.
    - `conversion/` — built-in and enum value conversion.
    - `diagnostics/` — structured errors, context lifetimes, and precedence.
    - `long_arg/` — long-option lookup, values, and flags.
    - `named_arg/` — named receivers, actions, and field policies.
    - `noexcept/` — exception specifications and allocation behavior.
    - `positional/` — fixed, optional, and collection positionals.
    - `routing/` — interleaving, negative numbers, separators, and remainder.
    - `short_arg/` — short-option values, aliases, and groups.
    - `api_contract.cpp` — entry-point contract.
    - `initialization.cpp` — aggregate initialization and reset behavior.
    - `integration.cpp` — cross-feature workflows.
    - `support.hpp` — shared parser test helpers.
    - `README.md` — purposes of top-level parser test entries.

Register every new test file with `clap_add_test` in `tests/CMakeLists.txt`,
following the existing conventions. Consult `tests/parse/README.md` for test
ownership and keep it accurate when changing the top-level layout.
Keep compile-only acceptance and rejection probes in `tests/compile/`, not in
the runtime feature directories under `tests/parse/`.

## Rules

- Every test case must cover a specific part of agreed behavior from
  API doc comments on public declarations or the user's requirements, not incidental implementation
  choices. Add tests only for a distinct
  requirement, boundary, or interaction it misses, not merely because more
  inputs or combinations are possible.
- Do not add tests for the AI's own mistakes introduced during the current
  session and then explicitly rejected by the user. When undoing such a mistake,
  remove tests that enshrine it; do not replace them with tests asserting that
  the rejected logic is absent or requiring its opposite outside the contract.
- For bugs in agreed behavior, demonstrate a failing regression test before
  fixing them; the rejected-session-behavior exception does not excuse this.
- Keep tests deterministic and independent of execution order: use local data,
  not network access, and drive waits with observable state, not sleeps.
- Never skip, disable, or weaken a failing test to make the suite pass. Do not
  relax assertions, delete agreed coverage, add failure allowances, or retry
  failures away. Fix the root cause.
- When agreed behavior changes, update affected expectations to enforce the new
  contract while preserving unrelated coverage. Removing tests for explicitly
  rejected, session-introduced behavior is not weakening agreed coverage.
- Always report modified or removed tests in the final response: name the file
  and case or section, explain why it changed or was removed, and state what
  agreed coverage remains or replaces it.

## Place New Coverage at the Smallest Test-Hierarchy Level

When adding coverage, choose the smallest suitable unit in the test hierarchy.
Try these levels in order, and stop at the first one that fits:

1. **Check** — add a `CHECK` or `REQUIRE` to an existing test case when it verifies
   another necessary aspect of that test case.
2. **Section** — (optional) add a `SECTION` inside an existing `TEST_CASE` only to reuse setup stage
before. Needed only if more than one section
3. **Test case** — add a `TEST_CASE` to the existing owning file for a distinct
   behavior that does not fit an existing case.
4. **File inside an existing directory** — create a file only for a large,
   cohesive group of tests that needs its own file.
5. **New directory** — create a directory only for a genuinely new group of
   tests, not for one case, one bug, or the current session's changes.

Do not split cases or create files merely to increase the test count. Do not
reorganize existing tests as a side effect of adding coverage.

## Finish

- Run commands inside `nix develop`. Build with `cmake --build build` and run the
  full suite with `ctest --test-dir build --output-on-failure`.
- Format changed C++ with `clang-format` as the last code-editing step.
- Report the verified result and anything left unverified. A failing test is
  not something to disable or defer to a follow-up.
