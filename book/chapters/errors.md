# Handling errors <!--! {#book-errors} -->

For a terminal program, formatting `result.error()` directly is often
enough. If you also want to point to the rejected argument, replace the
failure branch in [greet](basics.md) with:

```cpp
if (!result) {
    const auto &error = result.error();
    if (const auto &where = error.location())
        std::print(stderr, "argv[{}]: ", where->argument_index);
    std::print(stderr, "{}\n", error);
    return 2;
}
```

```text
$ ./greet --times=two
argv[1]: invalid value 'two' for '--times'
$ ./greet
missing required argument 'NAME'
```

The first error has a location. Its `token` is `--times=two`, and
`fragment()` gives you just `two` to highlight. The second error has no
location because the name was never supplied.

Use `error.code()` to branch on a `clap::parse_errc` instead of matching
message text. If you need to save a diagnostic, keep the string returned by
`to_string()`. Copying the error itself leaves it borrowing the input bytes
and any custom scanner message.

## Reject a value during conversion

`int` accepts zero and negative values. To require a positive count, define a type
for it and specialize `clap::scanner` before parsing. Include `<expected>`
and `<string_view>`.

```cpp
struct positive_count {
    int value;
};

template <>
struct clap::scanner<positive_count> {
    static std::expected<positive_count, clap::scan_error> scan(std::string_view text) noexcept {
        const auto count = clap::scanner<int>::scan(text);
        if (!count)
            return std::unexpected(count.error());
        if (*count <= 0)
            return std::unexpected(clap::scan_error{
                clap::scan_error::invalid_scanned_value, "Count must be positive"});
        return positive_count{.value = *count};
    }
};
```

Keep the option annotations and change the field to `positive_count times{1};`.
The application can access the count as `args.times.value`. Now `-n 0` reports
`clap::parse_errc::invalid_value` and `error.cause()` carries the scanner's
message. Checks that need more than one field belong after a successful
parse, once you've handled any help request.

Next: [Subcommands](subcommands.md).
