# Examples

Examples print parsed values, defaults, and selected subcommands to stdout.
On failure, the shared printer in `example_main.h` prints `error =` with
`code`, `location`, `context`, `starts_attached_value`, `cause`, and `supplied`,
then `message =` with the diagnostic formatted by `std::print`. The program exits with
status 2. Help requests print only their text.
Examples 01–06 are teaching programs with their own syntax. Examples 07–10
model selected command lines from the references below.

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
Enable both `CLAP_BUILD_EXAMPLES` and `CLAP_BUILD_TESTS` and build the full
project to include the `examples::` invocation checks in CTest.

## Programs

### `01_basic` — Fields and flags

Covers required and defaulted fields, an enum, flags, and counters.

```sh
./build/examples/01_basic input.txt -j8 --format json -nvv -o report.txt
./build/examples/01_basic input.txt --jobs=bad
```

In the second invocation, `error.location()->fragment()` is `"bad"` within
`argv[2]`, and `error.starts_attached_value()` is true.

### `02_aliases` — Aliases and constant actions

```sh
./build/examples/02_aliases --mode application/json --stdout --debug -v --quiet
```

### `03_files` — Positional collections

Covers positional collections and intermixed options. Each filename is one
argument, even if it contains commas. With no filenames the list is `["README.md"]`.

```sh
./build/examples/03_files out first.txt --dry-run second.txt
```

### `04_build_options` — Named collections

Covers named collections and repetition policies. Each `-I`, `-D`, `-W` or
`--priority` adds one value. Repeat the option to add another. For example,
`-DPAIR=x,y` supplies one definition. Repeating `--jobs` replaces the value;
repeating `--output` is an error.

```sh
./build/examples/04_build_options main.cpp -Iinclude --include vendor -DDEBUG=1 -j2 --jobs 8
```

### `05_commands` — Subcommands

Covers subcommands, required prefixes, and local scopes.

```sh
./build/examples/05_commands --verbose work add "Write examples" 2
```

### `06_help` — Custom help

Covers descriptions, value labels, and custom help names.

```sh
./build/examples/06_help write --usage
```

### `07_git` — Git command hierarchy

Covers a Git command hierarchy with `status`, `add`, `commit`, and nested `remote` commands.
Help uses annotated descriptions and value labels, explicit usage alternatives,
and categorized options and commands. A flattened repository-options struct
groups `-C` and `-c` under an inherited heading while retaining nested result
storage. Individual options and command types declare their own categories.
The example records each `-C` and `-c` in order within its own list, without
resolving directories or applying configuration. Each `commit -m` supplies one
message value; Git joins repeated values as separate paragraphs. Commas also
stay inside `status` and `add` pathspecs and `remote add -t` branch names.
This subset of `commit` takes options only.

```sh
./build/examples/07_git remote add --fetch --track main --no-tags origin https://example.com/repo.git
./build/examples/07_git commit -m "Hello, world!" -m "More detail."
./build/examples/07_git add -- "notes,old.txt" -draft.txt
./build/examples/07_git --help
./build/examples/07_git status -h
./build/examples/07_git commit --help
./build/examples/07_git help remote add
```

### `08_docker` — Docker-style remainder capture

Covers Docker-style remainder capture and custom short aliases.
Help uses `[OPTIONS]` summaries and shared alias labels such as `-e, --env list`.
Repeat `--env`, `--publish`, `--volume`, `--tag`, `--build-arg` or `--filter`
for more entries. Each occurrence stays intact. The example records the raw
values without Docker's validation or environment lookup. `run` options stop
at the image; even `--help` after it is part of the command.

```sh
./build/examples/08_docker run --rm -it -h demo -e MODE=test --pull never alpine sh -c "echo hi"
./build/examples/08_docker run -e PAIR=x,y -e MODE=test -v /src:/dst:ro,z alpine
./build/examples/08_docker run --help
```

### `09_mv` — GNU-style help

Uses one general form, `mv [OPTION]... SOURCE... DEST`, with a heading-free
option list and `--name=VALUE` labels. At least one source is required, and
the final operand is the destination. The last of `-f`, `-i` and `-n` wins.
This subset records `-T` without enforcing its single-source restriction.
It does not check directories or implement `-t` or optional-value options.

```sh
./build/examples/09_mv --help
./build/examples/09_mv -v first.txt second.txt out
./build/examples/09_mv -- "first,old.txt" "out,new.txt"
```

### `10_ssh` — OpenSSH-style synopsis

Shows lexicographically sorted short-flag clusters and hides detail sections.
Put options before the destination. Unlike OpenSSH, this example immediately
captures everything after it as a raw command. `-i`, `-L`, `-R` and `-o`
accumulate whole values. Supply multiple jumps in **one** `-J`, separated by
commas. `-t` and `-v` count occurrences rather than computing terminal and
logging modes. Flags such as `-4` and `-6` record presence independently.

The example accepts a numeric 16-bit `-p` (including zero), without service
lookup. OpenSSH rejects zero and can resolve service names. For repeated
`-p` or `-l`, clap keeps the last value; OpenSSH normally keeps the first.

```sh
./build/examples/10_ssh --help
./build/examples/10_ssh -vv -i key -p2222 host sh -c "echo hi"
./build/examples/10_ssh -tt -J first,second -i key,one -i key-two host
```

### Reference-style help

The Git, Docker, `mv`, and SSH examples are parsing-only subsets configured through
argument structs, settings, and help options, without custom renderers. They print
values rather than operating on repositories, containers, files, or remote hosts.

Ordinary vectors in these examples disable clap's default comma splitting
with `clap::no_delim`. Raw commands use `clap::remainder`, which always
preserves whole tokens.

Each command tree shares one help configuration. Git categorizes its options
and commands with `help_heading`; the other examples use standard command lists.
Synopses wrap to the configured width, and forwarded commands use flat
`[COMMAND...]` notation. SSH adds `--help` for this example. Help descriptions
and generated enum choices use clap's defaults. Version shortcuts are checked
only in the first argument, before parsing.

References:

- [Git](https://git-scm.com/docs/git), [status](https://git-scm.com/docs/git-status),
  [add](https://git-scm.com/docs/git-add), [commit](https://git-scm.com/docs/git-commit),
  [remote](https://git-scm.com/docs/git-remote)
- Docker [run](https://docs.docker.com/reference/cli/docker/container/run/),
  [build](https://docs.docker.com/reference/cli/docker/buildx/build/),
  [ps](https://docs.docker.com/reference/cli/docker/container/ls/)
- [GNU mv](https://www.gnu.org/software/coreutils/manual/html_node/mv-invocation.html)
- [OpenSSH](https://man.openbsd.org/ssh) and its [option handling](https://github.com/openssh/openssh-portable/blob/master/ssh.c)
