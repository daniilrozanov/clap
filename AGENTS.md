# Project
`clap` — C++26 library implementing console line argument parsing with one public API
in `include/clap/`. Headers are the single source of truth; No runtime dependencies.
This project distributed and developed using nix flakes. No dependencies considered
to be outside nix configuration, including build tools.

# Build & test
- Toolchain: CMake >= 3.30, Ninja, a compiler with
  C++26 and module support (recent Clang, GCC)
- Run commands inside the flake dev shell (`nix develop`, or your direnv setup).
- Configure: `cmake -S . -B build/dev -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON`
- Build: `cmake --build build/dev`
- All tests (headers): `ctest --test-dir build/dev --output-on-failure`
- One test: `ctest --test-dir build/dev -R "clap_checks::argument annotation inference" --output-on-failure`
- Never edit `build/` by hand; delete it to rebuild from scratch.

# Layout
- `include/clap/` — public headers; installed; the only place API declarations are written.
- `tests/` — shared test sources
- `cmake/` — helpers and `ClapConfig.cmake.in`.
- `examples/` — separate targets, not installed;

# Rules
- Follow [CAPABILITIES.md](CAPABILITIES.md) for target behavior; check applicable
  rules and exceptions before editing, and ask before relying on an open decision.
- Public headers must be self-contained: include what you use; no `using namespace` at header scope.
- Public API changes require header updates and tests; untested public headers are bugs.
  For changed behavior, check declaration validity, inferred metadata, token routing,
  conversion/validation boundaries, outcomes, and relevant interactions.
- For bugs, first demonstrate a failing regression test, then make the minimal fix
  and run the [Done](#done) checks. Never weaken tests or redefine requirements to
  accommodate broken code; report verified behavior and anything left unverified.
- New public headers are installed by `install(DIRECTORY include/ ...)`; do not add per-file lists.
- Every new test file must be registered with `clap_add_test(<name>)` in `tests/CMakeLists.txt`.
- Do not touch `build/`, `vendor/`, or any `*.generated.*` file.
- The dev build (`build/dev`) uses `-Wall -Wextra -Wpedantic`; `-Werror` is opt-in via `CLAP_WERROR=ON` (currently blocked by a warning in `clap.h`). Fix warnings; do not silence them without a comment.
- Module code must build on Clang, GCC, and MSVC without extensions. If a construct is
  unsupported, disable the module target for that compiler — never fork the header API.
- Prefer `std::` and existing helpers from `clap/detail/` over new dependencies. A new dependency requires updating `README.md` and `flake.nix`.
- Format with `clang-format -i` (config: `.clang-format`). Do not reformat unrelated lines.
- The version is set in `CMakeLists.txt` (`project(clap VERSION ...)`); do not bump it unless asked.

# Tests
- Tests must be deterministic: no sleeps, no network, no dependence on test order.
- Use Catch2 `REQUIRE`/`CHECK`; `assert` is compiled out in Release.

# Done
`cmake --build build/dev && ctest --test-dir build/dev --output-on-failure` passes, and
`clang-format --dry-run --Werror $(git diff --name-only -- '*.cpp' '*.cppm' '*.h' '*.hpp')` is clean.
