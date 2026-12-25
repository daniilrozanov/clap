# BUILD

Run every command from the `nix develop` shell (or an activated direnv environment). The `nix develop -c` prefix is omitted below.

## Environment

```sh
direnv allow .
```

## Build

### Development build

New Debug builds default to `-Og -g`. To update an existing build, add
`-DCMAKE_CXX_FLAGS_DEBUG="-Og -g"` to the configure command.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCLAP_BUILD_TESTS=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

cmake --build build

cmake --install build --prefix build/install
```

### Build without tests

```sh
cmake -S . -B build/no-tests -G Ninja -DCLAP_BUILD_TESTS=OFF

cmake --install build/no-tests --prefix build/install-no-tests
```

### Nix package

```sh
nix build .#default
```

## Building the documentation

Build the guide, examples, and API reference with `nix build .#docs`, then open
`result/share/doc/clap/html/index.html`.

For local edits, use the documentation shell, which supplies Doxygen and Doxygen Awesome:

```sh
nix develop .#docs
cmake -S . -B build/guide -G Ninja -DCLAP_BUILD_DOCS=ON -DCLAP_BUILD_TESTS=OFF
cmake --build build/guide --target clap_docs
```

Open `build/guide/docs/html/index.html`. After editing a chapter or header,
rerun the build command. `CLAP_BUILD_DOCS` defaults to `OFF`.

## Testing

The development shell defaults to four parallel CTest jobs. Override this with
`CTEST_PARALLEL_LEVEL` or pass `-j` with a job count to `ctest`.

```sh
ctest --test-dir build --output-on-failure

ctest --test-dir build -R "^compile_long_arg_" --output-on-failure

nix build .#checks.aarch64-linux.tests
```
