# Project
`clap` — C++26 library implementing console line argument parsing. It benefits from compile-time validation and parsing optimization using reflection.

# Rules

- Never skip, disable, or weaken a failing test — no continue-on-error, no expected-failure markers, no retries around flakiness. Fix the root cause. A failure on your branch is yours to fix now, even if it looks pre-existing (main is green), and never deferred to a follow-up PR.
- Follow [CAPABILITIES.md](CAPABILITIES.md) for target behavior; check applicable
  rules and exceptions before editing, and ask before relying on an open decision.
- Public headers must be self-contained: include what you use; no `using namespace` at header scope.
- Public API changes require header updates and tests; untested public headers are bugs.
  For changed behavior, check declaration validity, inferred metadata, token routing,
  conversion/validation boundaries, outcomes, and relevant interactions.
- For bugs, first demonstrate a failing regression test, then make the minimal fix
  and run the [Done](#done) checks. Report verified behavior and anything left unverified.
- New public headers are installed by `install(DIRECTORY include/ ...)`; do not add per-file lists.
- Every new test file must be registered with `clap_add_test(<name>)` in `tests/CMakeLists.txt`.
- Do not touch `build/`, `vendor/`, or any `*.generated.*` file.
- The development build (`build`) uses `-Wall -Wextra -Wpedantic`; `-Werror` is opt-in via `CLAP_WERROR=ON` (currently blocked by a warning in `clap.h`). Fix warnings; do not silence them without a comment.
- Prefer `std::` and existing helpers from `clap/detail/` over new dependencies. A new dependency requires updating `README.md` and `flake.nix`.
- Format with `clang-format -i` (config: `.clang-format`). Do not reformat unrelated lines.
- The version is set in `CMakeLists.txt` (`project(clap VERSION ...)`); do not bump it unless asked.

# Tests

- Tests must be deterministic: no sleeps, no network, no dependence on test order.
- Use Catch2 `REQUIRE`/`CHECK`; `assert` is compiled out in Release.

# Build & test

Toolchain is CMake, Ninja, a compiler with C++26 support (GCC).
This project distributed and developed using nix flakes. No dependencies considered
to be outside nix configuration, including build tools.

- Run commands inside the flake dev shell (`nix develop`).
- Configure: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON`
- Build: `cmake --build build`
- All tests (headers): `ctest --test-dir build --output-on-failure`
- One test: `ctest --test-dir build -R "checks::argument annotation inference" --output-on-failure`
- Never edit `build/` by hand; delete it to rebuild from scratch.

# Workflow

- Understand and design yourself. Read the code in order and think in this conversation. A subagent is for a narrow factual lookup — one or two at most — never for a judgment or a design. Mechanical batches (migrations, scans, multi-dimension review, the docs sync) go to subagents whose prompt fixes the spec and the acceptance criteria.
- Optimize the real scenario. First ask when the code actually runs and what the user experiences
- Stay in scope. A problem outside the task is reported, not fixed.
- Refactoring means improving the abstraction, not moving code. Understand what design problem the refactor solves before touching anything.
- Comments talk to the future reader, not the diff reviewer. The default for any change is zero new comments. Add one only when the final code, read on its own, would trap or mislead a competent reader — a non-obvious why, an invariant nothing enforces, a workaround for an external quirk that cost real debugging. Never comment what the code does or why the change is correct: that belongs in the PR description and becomes noise the moment it merges. Litmus test: cover the comment; if the surrounding code already tells the reader everything it said, delete it. When moving or rewriting code, existing comments that still explain the code DO survive — this rule is about adding, not preserving.
- Apply cleanup and style instructions project-wide. Grep for every occurrence and fix them in one pass, not just the file under discussion.
- Minimal and absolute requirement for feature to be done is green build, tests and format style.
- Calibrate confirmation to impact. Small reversible changes: just do them. Architecture decisions, API changes, large refactors: propose first.

# Layout
- `./include/clap/` — public headers;
- `./include/clap/clap.h` — all library API
- `./include/clap/annotations.h` — declarations only needed for user's argument struct definition. Small as possible and without heavy template instantiations and huge transitive includes.
- `./include/clap/parse.h` — parse functions, it's helpers and support struct
- `./tests/` — shared test sources
- `./cmake/` — helpers and `ClapConfig.cmake.in`.
- `./examples/` — separate targets, not installed;
