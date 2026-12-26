# Introduction {#mainpage}

clap is a header-only command-line parser for C++26. Describe a command with a
struct, then call @ref clap::parse to fill it from `argc` and `argv`. The compiler
checks the declarations and generates the help text. At runtime, your program
decides what to print and when to exit.

## Guide

1. @subpage book-installation — compile `greet` or add clap to a CMake project.
2. @subpage book-basics — declare the arguments, handle the result, and try the command.
3. @subpage book-options — choose defaults and handle repeated options.
4. @subpage book-help — label arguments and adjust the usage line.
5. @subpage book-errors — report errors and locate bad input.
6. @subpage book-subcommands — select and dispatch a command.

## API reference

Include `<clap/clap.h>` for the complete API. See @ref parsing-rules for
declaration requirements, token precedence and how parsing finishes.

| Task | Start here |
| --- | --- |
| Define options and describe them in help | @ref clap::short_arg, @ref clap::long_arg, @ref clap::description |
| Select child commands | @ref clap::subcommand |
| Parse arguments and handle help requests | @ref clap::parse, @ref clap::parse_result, @ref clap::help_request |
| Diagnose invalid input | @ref clap::parse_error, @ref clap::parse_errc, @ref clap::input_location, @ref clap::input_context |
| Configure parsing and built-in help | @ref clap::settings |
| Convert text to a value | @ref clap::scanner, @ref clap::scan_error |
| Customize help output | @ref clap::default_help, @ref clap::help_options |
