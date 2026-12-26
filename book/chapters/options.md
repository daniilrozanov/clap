# Options <!--! {#book-options} -->

In [The Basics](basics.md), `-n` and `--times` set the same field. Try giving
`greet` both spellings, or combining `-e` and `-n` in one token:

```text
$ ./greet Ada -n2 --times 1
$ ./greet Ada -en2
```

The first command sets `times` to `1` because the last assignment wins by
default. In `-en2`, `-e` sets `excited` to `true`, then `-n` takes the
remaining `2` as its value. Write `-n2` or `--times=2`: in `-n=2` the `=`
is part of the value.

## What if the next word looks like an option?

```text
$ ./greet --times --help
invalid value '--help' for '--times'
$ ./greet -- --help
```

An option waiting for a value takes the next token, even `--help` or `--`.
Otherwise, `--` ends option recognition. Use it before a positional value
that starts with a dash, such as `--help` above, which becomes the name.

## Choose what omission means

The sample's optional `output` field is set by `-o log.txt`; omitting it
leaves `std::nullopt`. An application could use that to write to the terminal.
Use `std::string output = "log.txt"` for a default file, or `std::string output`
to require one. In all three cases, `-o` itself still needs a value.

The `format` field defaults to `file_format::pdf`. With `clap::enum_flags`,
`--docx` sets the same value as `--format=docx` or `-f docx`.

## Keep more than the last value

With `clap::count`, each `-v` increments `verbosity`. The `--info` alias
sets it to 3, so `-vv --info` gives 3 and `--info -vv` gives 5.

For multiple tags, add a field and include `<vector>`:

```cpp
[[=clap::long_arg("tag")]]
std::vector<std::string> tags;
```

Then `-vv --tag work,urgent --tag home` gives a count of two and three tags
in order. Each `--tag` takes one token. To keep commas
inside a tag, add `=clap::no_delim` to the field's annotations. Shell quotes
alone won't prevent splitting.

To reject a second output file, add `=clap::on_repeat(clap::repeat_policy::error)`
to `output`. To set a default for the whole command tree, pass a
`constexpr clap::settings` value as the second template argument of
`clap::parse`. The [04_build_options example](../../examples/README.md)
rejects repeated assignments by default but lets `--jobs` take the last value.

Next: [Formatting help](help.md).
