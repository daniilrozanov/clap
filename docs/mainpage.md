# Introduction {#mainpage}

clap is a header-only command-line parser for C++26. Describe a command with a
struct, then call @ref clap::parse to fill it from `argc` and `argv`. The compiler
checks the declarations and generates the help text. At runtime, your program
decides what to print and when to exit.

The guide builds a small program called `greet`:

```text
$ ./greet Ada
Hello, Ada.
$ ./greet --times 2 Ada --excited
Hello, Ada!
Hello, Ada!
```

## Guide

1. @subpage book-installation — compile the example or add clap to a CMake project.
2. @subpage book-basics — declare the arguments, handle the result, and try the command.

## API reference

Include `<clap/clap.h>` for the complete API.

| Task | Start here |
| --- | --- |
| Define options and describe them in help | @ref clap::short_arg, @ref clap::long_arg, @ref clap::description |
| Parse arguments and handle help requests | @ref clap::parse, @ref clap::parse_result, @ref clap::help_request |
| Diagnose invalid input | @ref clap::parse_error, @ref clap::parse_errc, @ref clap::input_location, @ref clap::input_context |
| Configure parsing and built-in help | @ref clap::settings |
| Convert text to a value | @ref clap::scanner, @ref clap::scan_error |
| Customize help output | @ref clap::default_help, @ref clap::help_options |
