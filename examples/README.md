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
Help uses annotated descriptions and value labels, explicit usage alternatives,
and categorized options and commands. A flattened repository-options struct
groups `-C` and `-c` under an inherited heading while retaining nested result
storage. Individual options and command types declare their own categories.

```sh
./build/examples/07_git remote add --fetch --track main --no-tags origin https://example.com/repo.git
./build/examples/07_git --help
./build/examples/07_git status -h
./build/examples/07_git commit --help
./build/examples/07_git help remote add
```

### `08_docker` — Docker-style remainder capture

Covers Docker-style remainder capture and custom short aliases.
Help uses `[OPTIONS]` summaries and shared alias labels such as `-e, --env list`.

```sh
./build/examples/08_docker run --rm -it -h demo -e MODE=test --pull never alpine sh -c "echo hi"
./build/examples/08_docker run --help
```

### `09_mv` — GNU-style help

Uses one general form, `mv [OPTION]... SOURCE... DEST`, with a heading-free
option list and `--name=VALUE` labels. This parsing-only subset records flags
and operands; it does not move files or implement `-t` and optional-value options.

```sh
./build/examples/09_mv --help
./build/examples/09_mv -v first.txt second.txt out
```

### `10_ssh` — OpenSSH-style synopsis

Shows lexicographically sorted short-flag clusters and hides detail sections.
Options precede the destination; all subsequent tokens are captured as a raw
command. Repeated options retain whole values, including commas.

```sh
./build/examples/10_ssh --help
./build/examples/10_ssh -vv -i key -p2222 host sh -c "echo hi"
```

### Reference-style help

The Git, Docker, `mv`, and SSH examples are parsing-only subsets configured through
argument structs, settings, and help options, without custom renderers. They print
values rather than operating on repositories, containers, files, or remote hosts.

Each command tree shares one help configuration. Git categorizes its options
and commands with `help_heading`; the other examples use standard command lists.
Synopses wrap to the configured width, and forwarded commands use flat
`[COMMAND...]` notation. SSH adds `--help` for this example. Built-in descriptions
and generated enum choices use clap's defaults.

References: [Git](https://git-scm.com/docs/git),
[Docker](https://docs.docker.com/reference/cli/docker/),
[GNU mv](https://www.gnu.org/software/coreutils/manual/html_node/mv-invocation.html),
[OpenSSH](https://man.openbsd.org/ssh).
