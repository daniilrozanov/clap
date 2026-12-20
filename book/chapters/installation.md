# Installation {#book-installation}

clap is header-only. You need GCC 16 or newer with C++26 reflection support.
For CMake projects, use CMake 3.30 or newer.

## Try the example

Clone the repository. On Linux, you can use `nix develop` to get the compiler
and build tools:

```sh
git clone https://github.com/daniilrozanov/clap.git
cd clap
nix develop
```

Compile the example directly from the checkout:

```sh
g++ -std=c++26 -freflection -Iinclude book/code/greet.cpp -o greet
./greet Ada
```

Once the program prints `Hello, Ada.`, continue to [The Basics](basics.md)
to walk through the code.

To use clap in your own source, include its umbrella header:

```cpp
#include <clap/clap.h>
```

Keep the whole `include/clap/` directory together. The umbrella header includes
the other headers, so point `-I` at the directory **containing** `clap/`.
There is no separate library to link.

## Add the checkout to a CMake project

Suppose your project contains `CMakeLists.txt`, `greet.cpp` (copied from
`book/code/`), and a checkout of clap in `clap/`. Put this in `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.30)
project(greet LANGUAGES CXX)

add_subdirectory(clap)
add_executable(greet greet.cpp)
target_link_libraries(greet PRIVATE Clap::clap)
```

The `Clap::clap` target supplies the include directory, C++26 requirement,
and `-freflection`. Build from your project directory:

```sh
cmake -S . -B build -G Ninja
cmake --build build
./build/greet --help
```

## Use an installed copy

To share one installation across projects, install the headers and CMake
package into a local prefix. Run these commands from the directory containing
the `clap/` checkout:

```sh
cmake -S clap -B build-clap -G Ninja -DCLAP_BUILD_TESTS=OFF
cmake --install build-clap --prefix "$PWD/prefix"
```

A standalone build enables tests by default. Disabling them here removes the
need for Catch2. Documentation is off by default.

In the example project, replace `add_subdirectory(clap)` with:

```cmake
find_package(Clap CONFIG REQUIRED)
```

Keep the same `Clap::clap` target and tell CMake where to find the package:

```sh
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="$PWD/prefix"
cmake --build build
```
