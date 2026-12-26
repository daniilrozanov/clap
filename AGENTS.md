# Project
`clap` — C++26 library implementing console line argument parsing. It benefits from compile-time validation and parsing optimization using reflection.

# Rules

- Never skip, disable, or weaken a failing test — no continue-on-error, no expected-failure markers, no retries around flakiness. Fix the root cause. A failure on your branch is yours to fix now, even if it looks pre-existing (main is green), and never deferred to a follow-up PR.
- Public header docs define agreed behavior. Look up the relevant declaration
  and matching `@section` in [parse.h](include/clap/parse.h) for interactions.
  Check applicable rules, exceptions and [todo.md](todo.md) open decisions
  before editing, and ask before relying on an open decision.
- Document each rule once: on its declaration or under `@page parsing-rules`
  in `parse.h`. Update `book/chapters/` when a walkthrough changes. Keep
  `README.md` to the quick start and links.
- Public headers must be self-contained: include what you use; no `using namespace` at header scope.
- Public API changes require header updates and tests; untested public headers are bugs.
  For changed behavior, check declaration validity, inferred metadata, token routing,
  conversion/validation boundaries, outcomes, and relevant interactions.
- For bugs in agreed behavior, first demonstrate a failing regression test, then
  make the minimal fix and run the [Done](#done) checks. Report verified behavior
  and anything left unverified.
- New public headers are installed by `install(DIRECTORY include/ ...)`; rely on that directory install.
- Every new test file must be registered with `clap_add_test(<name>)` in `tests/CMakeLists.txt`.
- Treat `build/`, `vendor/`, and any `*.generated.*` file as read-only.
- The development build (`build`) always uses `-Wall -Wextra -Wpedantic`; `-Werror` is opt-in via `CLAP_WERROR=ON` (currently blocked by a warning in `clap.h`). Fix warnings; silence them only with an accompanying comment.
- Prefer `std::` and existing helpers from `clap/detail/` over new dependencies. A new dependency requires updating `README.md` and `flake.nix`.
- Always format with `clang-format`. Never format by yourself (manually). Run formatter only as a last step, after all other code changes are done.
- The version is set in `CMakeLists.txt` (`project(clap VERSION ...)`); change it only when asked.

# Validation ownership

- Declaration/schema validation has one owner: immutable command schema
  construction required by parser instantiation, including inspection of its
  exception specification.
- Scanners, metadata extraction, lookup-table generation, help generation, and
  exception analysis must not repeat declaration checks. Distinguish declaration
  validation from runtime input conversion checks.
- Do not introduce additional validation entry points without explicit approval.

# Tests

- Regression tests protect agreed behavior, not incidental implementation choices.
- When undoing behavior explicitly rejected by the user and introduced in the
  current change, remove tests that enshrine that behavior. This removes a
  rejected requirement; it does not weaken agreed coverage. Do not automatically
  replace them with tests requiring the opposite behavior outside the agreed
  contract.
- This does not excuse omitting regression coverage for bugs in agreed behavior.
- Tests must be deterministic: drive waits with real state rather than sleeps, use local data rather than network access, and keep each test independent of order.
- Use Catch2 `REQUIRE`/`CHECK`; `assert` is compiled out in Release.

# Build & test

Toolchain is CMake, Ninja, a compiler with C++26 support (GCC).
This project is distributed and developed using nix flakes. All dependencies, including build tools, come from the nix configuration.

- Run commands inside the flake dev shell (`nix develop`).
- Configure: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON`
- Build: `cmake --build build`
- All tests (headers): `ctest --test-dir build --output-on-failure`
- One test: `ctest --test-dir build -R "schema::optional positional validation" --output-on-failure`
- Rebuild from scratch by deleting `build/`; let the build system own its contents.

# Workflow

- Understand and design yourself. Read the code in order and think in this conversation. Use a subagent for a narrow factual lookup — one or two at most — and keep judgments and design in this conversation. Mechanical batches (migrations, scans, multi-dimension review, the docs sync) go to subagents whose prompt fixes the spec and the acceptance criteria. Set subagent's reasonong level and model lower than yours depending on task's complexity - Medium or Lower/Sol or terra.
- Optimize the real scenario. First ask when the code actually runs and what the user experiences.
- Stay in scope. Report a problem outside the task.
- Refactoring means improving the abstraction; treat moving code as a separate change. Understand what design problem the refactor solves before touching anything.
- Comments serve the future reader; the PR description serves the diff reviewer. Add one only when the final code, read on its own, would trap or mislead a competent reader — a why that is hard to infer, an invariant only this comment captures, a workaround for an external quirk that cost real debugging. Keep descriptions of what the code does and why the change is correct in the PR description, where they inform review and stay out of the merged code. Litmus test: cover the comment; if the surrounding code already tells the reader everything it said, delete it. When moving or rewriting code, existing comments that still explain the code DO survive — this rule governs additions; preserve existing explanations.
- Apply cleanup and style instructions project-wide: grep for every occurrence and fix them all in one pass.
- Minimal and absolute requirement for feature to be done is green build, tests and format style.
- Calibrate confirmation to impact. Small reversible changes: just do them. Architecture decisions, API changes, large refactors: propose first.

## Minimal changes

- Prefer existing file ownership. Before creating a header or moving functions,
  identify the approved requirement that makes the change necessary.
- A dependency introduced by your own proposed design is not justification for
  expanding the change: reconsider the design first.
- When correcting a rejected design, remove its supporting code, tests, and
  documentation together. Do not preserve unnecessary abstractions.

# Layout
- `./include/clap/` — public headers;
- `./include/clap/clap.h` — all library API
- `./include/clap/annotations.h` — declarations only needed for user's argument struct definition. As small as possible: favor light includes and minimal template instantiation.
- `./include/clap/parse.h` — parse function
- `./tests/` — shared test sources
- `./cmake/` — helpers and `ClapConfig.cmake.in`.
- `./examples/` — separate targets, built locally and kept out of the install set;
