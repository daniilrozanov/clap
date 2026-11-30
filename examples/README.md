# Examples

## Build all examples

These small programs **parse the command line and print the resulting state to
stdout** — the values you supplied, the defaults that were applied, and which
subcommand was selected. They do not open files, run Git, or talk to Docker.
Parse errors are printed and the program exits with status 2; help and version
requests print only their text.

You need GCC 16 or newer with C++26 reflection support, CMake 3.30 or newer,
and Ninja. If Nix is installed, enter the provided development shell first.
If you do not use Nix, skip `nix develop` and use your local toolchain.

```sh
nix develop  # only if Nix is installed

cmake -S . -B build/dev -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCLAP_BUILD_EXAMPLES=ON \
  -DCLAP_BUILD_TESTS=OFF

cmake --build build/dev --target clap_examples
```

This builds only the examples. The executables are placed in
`build/dev/examples/`. The examples are not installed with the library.

## What each example gives you

### `01_basic` — The common case

**About 90% of command-line tools need only this example.** It shows a normal
tool invocation: one required input, an optional output, a numeric setting, a
format choice, a flag, and a repeatable verbosity counter. Declaring the
argument fields gives you defaults, required-argument checks, type conversion,
errors, and `--help`.

```sh
./build/dev/examples/01_basic input.txt -j8 --format Json -nvv -o report.txt
```

### `02_aliases` — Shortcuts and presets

Gives users several convenient ways to say the same thing. A short flag or an
alternative long name reaches the same value, and a zero-value name can act as
a preset: `--stdout` means "write to standard output", `--json` selects JSON,
`--quiet` resets verbosity. This is useful for friendly CLIs without writing
extra parsing code.

```sh
./build/dev/examples/02_aliases --mode application/json --stdout --debug -v --quiet
```

### `03_files` — Processing a list of files

Lets a tool accept a destination and any number of input files. Users can mix
ordinary options between filenames, rely on a default file list, and use `--`
to pass names that begin with a dash.

```sh
./build/dev/examples/03_files out first.txt --dry-run second.txt
```

### `04_build_options` — Compiler-style repeatable options

Shows options that may be repeated: include paths, defines, warning levels, and
priorities. Each occurrence adds one value, so a command can grow naturally as
users add more inputs. It also shows strict handling that rejects accidentally
repeated single-value options such as output paths.

```sh
./build/dev/examples/04_build_options main.cpp -Iinclude --include vendor -DDEBUG=1 -j2 --jobs 8
```

### `05_commands` — Organizing a CLI into subcommands

Use this when one tool grows into several operations. Users choose a command,
and each command has its own options and positionals. The example also shows
that a parent-level argument such as a workspace can come before the command,
and that options from another command are rejected instead of being guessed.

```sh
./build/dev/examples/05_commands --verbose work add "Write examples" 2
```

### `06_help_and_version` — A discoverable CLI

Shows how to give users useful `--help` output: descriptions, value labels,
documented choices, and the correct command path. It also shows custom help and
version names, so a program can avoid reserving `-h` or can expose `--about`.
Help can be requested without satisfying required arguments, but it never hides
an error that appeared earlier on the command line.

```sh
./build/dev/examples/06_help_and_version write --usage
```

### `07_git` — A familiar multi-level command line

A parsing-only subset of Git: global options plus `status`, `add`, `commit`,
and nested `remote` commands. It gives users realistic behavior such as
repeatable commit messages, command aliases, and separate option scopes. Use it
as a reference when your own tool resembles an established command tree.
Nothing is executed against a repository.

```sh
./build/dev/examples/07_git remote add --fetch --track main --no-tags origin https://example.com/repo.git
```

### `08_docker` — Forwarding arguments to another program

A parsing-only subset of Docker with `run`, `build`, and `ps`. The important
user-facing feature is raw forwarding: everything after the image name belongs
to the command inside the container, even if it looks like an option. This lets
a wrapper pass arguments through unchanged. As with Docker, `--help` is the help
option, while `-h` means hostname and `-v` means volume.

```sh
./build/dev/examples/08_docker run --rm -it -h demo -e MODE=test --pull never alpine sh -c "echo hi"
```
