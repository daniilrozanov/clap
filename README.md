# clap

clap is a header-only command-line parser built on C++26 reflection.
At compile time, it validates your argument declarations, specializes the
parser for your struct, and generates `--help`.

## Install and build

Use GCC 16 or newer with reflection support. [Add `Clap::clap` to a CMake
project](book/chapters/installation.md) or compile [the example below](book/code/greet.cpp)
from the repository root:

```sh
g++ -std=c++26 -freflection -Iinclude book/code/greet.cpp -o greet
```

## Usage

```cpp
#include <clap/clap.h>

#include <cstdio>
#include <optional>
#include <print>
#include <string>
#include <variant>

enum class file_format {
    pdf,
    docx,
    djvu
};

struct [[=clap::command_name("greet")]] arguments {
    std::string name;

    [[=clap::short_arg('n'), =clap::long_arg]]
    int times = 1;

    [[=clap::short_arg, =clap::long_arg, =clap::long_arg("wow")]]
    bool excited;

    [[=clap::short_arg('o'), =clap::long_arg]]
    std::optional<std::string> output;

    [[=clap::short_arg, =clap::long_arg, =clap::enum_flags]]
    file_format format = file_format::pdf;

    [[=clap::short_arg('v'), =clap::long_arg("info", 3), =clap::count]]
    int verbosity;
};

int main(int argc, char **argv) {
    const auto result = clap::parse<arguments>(argc, argv);
    if (!result) {
        std::print(stderr, "{}\n", result.error());
        return 2;
    }
    if (const auto *help = std::get_if<clap::help_request>(&*result)) {
        std::print("{}", help->text);
        return 0;
    }

    const arguments& args = std::get<arguments>(*result);
    (void)args; // Pass the parsed arguments to your application here.
}
```

```console
$ ./greet Ada -n 2 --excited
$ ./greet Ada -en2
$ ./greet Grace --format=docx -o greeting.docx -vv
$ ./greet Lin -f djvu --info --wow
$ ./greet Alan --pdf -o greeting.pdf

$ ./greet --help
Usage: greet [-n TIMES] [-e] [-o OUTPUT] [-f FORMAT] [-v] [-h] NAME

$ ./greet Ada --times two
invalid value 'two' for '--times'
```

## References

[Guide](book/README.md) · [Examples](examples/README.md) ·
[Parsing rules](include/clap/parse.h) · [Build the API reference](BUILD.md#building-the-documentation) ·
[Development](BUILD.md) · [MIT license](LICENSE)
