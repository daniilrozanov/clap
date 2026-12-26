# Formatting help <!--! {#book-help} -->

Run `./greet --help` to see the default output. To make
`-n TIMES` read `-n COUNT` and explain the default, change the declaration
of `times`:

```cpp
[[=clap::short_arg('n'), =clap::long_arg, =clap::value_name("COUNT"),
  =clap::description("Number of greetings (default: 1).")]]
int times = 1;
```

`clap::value_name` changes the label while `--times` stays the same.
Mention useful defaults in the description: clap generates help at compile
time, when the result of a member initializer may be unknown.

## Shorten the usage line

Once there are too many options to scan at a glance, summarize them and
keep the details below. Replace the call in `greet` with:

```cpp
constexpr clap::default_help layout{
    .options = {.usage = clap::usage::minimal},
};
const auto result = clap::parse<arguments, clap::settings{}, layout>(argc, argv);
```

The first line becomes `Usage: greet [OPTIONS] NAME`. The Options section
still lists all spellings of each option. For a longer list, put
`=clap::help_heading("Output:")` on related fields to group them together.

## Change how users ask for help

If you need `-h` for another option, change the parser settings:

```cpp
constexpr clap::settings settings{
    .help_names = {clap::short_arg('H'), clap::long_arg("help")},
};
const auto result = clap::parse<arguments, settings, layout>(argc, argv);
```

This list replaces the defaults, so include `--help` explicitly to keep it.
The second template argument controls which tokens the parser accepts.
The third controls how the resulting `clap::help_request` looks.

For more layouts, compare `07_git` (categories and aliases), `09_mv` (a short
synopsis) and `10_ssh` (grouped flags) in the [examples](../../examples/README.md).
If `clap::help_options` doesn't cover your layout, derive from
`clap::default_help` to replace individual steps such as `usage()`.

Next: [Handling errors](errors.md).
