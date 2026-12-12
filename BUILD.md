# BUILD

Run every command from the `nix develop` shell (or an activated direnv environment). The `nix develop -c` prefix is omitted below.

## Environment

```sh
direnv allow .
```

## Build

### Development build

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

## Testing

```sh
ctest --test-dir build --output-on-failure

ctest --test-dir build -R "longnames" --output-on-failure

nix build .#checks.aarch64-linux.tests
```
