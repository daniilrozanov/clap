# The Basics <!--! {#book-basics} -->

The `greet` program parses a name, an optional count, and other options.
These two commands populate the same fields:

```text
$ ./greet Ada -n 2 -e
$ ./greet --excited --times=2 Ada
```

Both set `name` to `Ada`, `times` to `2`, and `excited` to `true`. The
program is silent on success; an application can use the resulting fields.

See [Installation](installation.md) for the build commands.

<!--! \include greet.cpp
\cond
-->
[Read the complete program in greet.cpp](../code/greet.cpp).
<!--! \endcond -->

## Declare the arguments

`arguments` is an ordinary C++ aggregate. Its public fields describe the
command line and store the parsed values. The `[[=...]]` annotations add
information that the field types alone cannot express.

- **`name` is positional.** It has no option name, so the first positional
  token fills it. The `std::string` has no member initializer, which makes the
  name required.
- **`times` takes a value.** `clap::short_arg('n')` gives it the spelling `-n`.
  The bare `clap::long_arg` infers `--times` from the field name. Both spellings
  assign the same `int` field. Omit the option and its initializer supplies
  `1`. Remove the initializer and the option becomes required.
- **`excited` is a flag.** The bare `clap::short_arg` infers `-e` from the first
  letter. A named `bool` takes no value. Here it starts out false, and
  `-e`, `--excited`, or `--wow` sets it to true.

clap checks these declarations when the compiler instantiates `clap::parse`.
For example, giving both `times` and `excited` the short name `-n` is a
compile-time error. Passing `-n two` is a runtime input error.

## Handle the result

`clap::parse<arguments>(argc, argv)` skips the program name at `argv[0]` and
parses the remaining tokens. The return value, `clap::parse_result<arguments>`,
has two layers:

1. Check the `std::expected`. On failure, `result.error()` is a
   `clap::parse_error<arguments>`. The example prints its diagnostic to
   standard error and returns exit code 2.
2. On success, `*result` is a `std::variant`. If `std::get_if` finds a
   `clap::help_request`, the example prints its text and returns. Otherwise,
   `std::get<arguments>(*result)` gives you the populated struct.

Both `-h` and `--help` work by default, even without the required name.
The usage line gets `greet` from `clap::command_name`, so renaming the
executable does not change the help text.

Next, try [combining and repeating options](options.md), or change what
`greet` prints for [help](help.md) and [errors](errors.md).
