# Examples

Examples print parsed values, defaults, and selected subcommands to stdout.
Parse errors are printed with exit status 2; help and version requests print
only their text.

## Build

See [BUILD.md](../BUILD.md) for the development environment.

```sh
nix develop

cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCLAP_BUILD_EXAMPLES=ON \
  -DCLAP_BUILD_TESTS=OFF

cmake --build build --target clap_examples
```

Executables are built in `build/examples/` and are not installed with the library.

## Programs

### `01_basic` — Fields and flags

Covers required and defaulted fields, an enum, flags, and counters.

```sh
./build/examples/01_basic input.txt -j8 --format json -nvv -o report.txt
```

### `02_aliases` — Aliases and constant actions

```sh
./build/examples/02_aliases --mode application/json --stdout --debug -v --quiet
```

### `03_files` — Positional collections

Covers positional collections and intermixed options.

```sh
./build/examples/03_files out first.txt --dry-run second.txt
```

### `04_build_options` — Named collections

Covers named collections and repetition policies.

```sh
./build/examples/04_build_options main.cpp -Iinclude --include vendor -DDEBUG=1 -j2 --jobs 8
```

### `05_commands` — Subcommands

Covers subcommands, required prefixes, and local scopes.

```sh
./build/examples/05_commands --verbose work add "Write examples" 2
```

### `06_help_and_version` — Help and version

Covers descriptions, value labels, and custom help and version names.

```sh
./build/examples/06_help_and_version write --usage
```

### `07_git` — Git command hierarchy

Covers a Git command hierarchy with `status`, `add`, `commit`, and nested `remote` commands.

```sh
./build/examples/07_git remote add --fetch --track main --no-tags origin https://example.com/repo.git
```

### `08_docker` — Docker-style remainder capture

Covers Docker-style remainder capture and custom short aliases.

```sh
./build/examples/08_docker run --rm -it -h demo -e MODE=test --pull never alpine sh -c "echo hi"
```
