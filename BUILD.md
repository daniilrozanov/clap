# BUILD

Run every command from the `nix develop` shell (or an activated direnv environment). The `nix develop -c` prefix is omitted below.

## Environment

Allow the direnv environment.

```sh
direnv allow .
```

## Build

### Development build

Configure a Debug build with tests and `compile_commands.json`.

```sh
cmake -S . -B build/dev -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCLAP_BUILD_TESTS=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
```

Build the project and tests.

```sh
cmake --build build/dev
```

Install into a local prefix.

```sh
cmake --install build/dev --prefix build/install
```

### Build without tests

Configure a build without tests.

```sh
cmake -S . -B build/no-tests -G Ninja -DCLAP_BUILD_TESTS=OFF
```

Install the build without tests.

```sh
cmake --install build/no-tests --prefix build/install-no-tests
```

### Nix package

Build the Nix package.

```sh
nix build .#default
```

## Testing

Run all tests.

```sh
ctest --test-dir build/dev --output-on-failure
```

Run one test.

```sh
ctest --test-dir build/dev -R "longnames" --output-on-failure
```

Build the package and run the tests through Nix for the current aarch64 system.

```sh
nix build .#checks.aarch64-linux.tests
```
