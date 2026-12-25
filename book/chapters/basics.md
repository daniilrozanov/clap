# The Basics {#book-basics}

The `greet` program takes a name, an optional number of greetings, and a flag
that changes the punctuation. These two commands ask for the same thing:

```text
$ ./greet Ada -n 2 -e
Hello, Ada!
Hello, Ada!
$ ./greet --excited --times=2 Ada
Hello, Ada!
Hello, Ada!
```

Here is the complete program from `book/code/greet.cpp`. See
[Installation](installation.md) for the build commands.

\include greet.cpp

## Declare the arguments

`arguments` is an ordinary C++ aggregate. Its public fields describe the
command line and store the parsed values. The `[[=...]]` annotations add
information that the field types alone cannot express.

- **`name` is positional.** It has no option name, so the first positional
  token fills it. The `std::string` has no member initializer, which makes the
  name required. The description only changes the help text.
- **`times` takes a value.** `clap::short_arg('n')` gives it the spelling `-n`.
  The bare `clap::long_arg` infers `--times` from the field name. Both spellings
  assign the same `unsigned` field. Omit the option and its initializer supplies
  `1`. Remove the initializer and the option becomes required.
- **`excited` is a flag.** The bare `clap::short_arg` infers `-e` from the first
  letter. A named `bool` takes no value: it starts out false here, and either
  `-e` or `--excited` sets it to true.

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
The usage line gets `greet` from `clap::command_name`,
so renaming the executable does not change the help text.

```text
$ ./greet --help
Usage: greet [-n TIMES] [-e] [-h] NAME

Print a greeting.

Arguments:
  NAME (required)  Who to greet.

Options:
  -n, --times TIMES  (optional)  Number of greetings.
  -e, --excited      (optional)  Use an exclamation mark.
  -h, --help         Show help
```

## Try different inputs

You can combine short options. In `-en2`, `-e` sets the flag, then `-n`
takes the rest of the token as its value. If the same scalar option occurs
twice, the last assignment wins by default.

```text
$ ./greet Ada -en2
Hello, Ada!
Hello, Ada!
$ ./greet Ada -n2 --times 1
Hello, Ada.
```

A value-taking option consumes the next token when it has no attached value.
That explains the difference between these invocations:

```text
$ ./greet -n
missing value for '-n'
$ ./greet --times --help
invalid value '--help' for '--times'
$ ./greet -- --help
Hello, --help.
```

In the second command, `--help` is the value of `--times`, and it cannot be
converted to an unsigned integer. In the last command, `--` ends option
recognition, so `--help` becomes the name to greet.

## Inspect an error

For `./greet --times=two`, `result.error().to_string()` returns an owned
message. You can also inspect the failure directly:

```cpp
const auto &error = result.error();
// error.code() == clap::parse_errc::invalid_value
// error.location()->argument_index == 1
// error.location()->fragment() == "two"
// error.starts_attached_value()
```

Check `location()` before dereferencing it in a general handler. A missing
`name`, for example, has no location. The location borrows the token text.
Keep that text alive and unchanged until you finish using the location or
formatting the message.
