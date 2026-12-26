# Subcommands <!--! {#book-subcommands} -->

When `add` needs a title and `list` needs a flag, give each command its own
struct. A `std::variant` holds the arguments for the command the user chose.
Here is a small version of `05_commands` from the [examples](../../examples/README.md):

```cpp
struct add {
    std::string title;
};

struct list {
    [[=clap::long_arg]] bool all;
};

struct commands {
    std::string workspace;
    [[=clap::long_arg]] bool verbose;
    [[=clap::subcommand]] std::variant<add, list> command;
};
```

## Put options with their command

In `commands --verbose work list --all`, the parent receives `--verbose`
and the workspace `work`. The next positional token, `list`, selects the
child. From then on only its options apply. Moving `--verbose` after `list`
would make it an unknown option.

`commands work add "Write notes"` selects `add` and sets its title.
To give a command another spelling, put `clap::command_name` on its type.
To share a set of fields across commands, put them in a struct and use
`clap::flatten` where you want those options to appear.

## Call the selected handler

Parse `commands` and handle errors and help as in [The Basics](basics.md).
If you have a `run` overload for each child, dispatch with `std::visit`:

```cpp
const auto &args = std::get<commands>(*result);
std::visit([&](const auto &child) { run(args.workspace, child); }, args.command);
```

`commands work` alone reports a missing command. If the parent can do useful
work on its own, put `std::monostate` first in the variant and handle that
alternative too. A child can itself contain a selector: `07_git` uses this
pattern for `remote`, `remote add` and `remote rm`.

## Ask for help or pass arguments through

`commands work help add` and `commands work add --help` both show the help
for `add` without requiring a title. The workspace comes before the selector,
so it must come before `help` too.

For a command that launches another program, mark its final vector with
`clap::remainder`. In `08_docker run alpine sh --help`, capture begins as
soon as `alpine` fills the image field. The vector receives `sh` and `--help`
unchanged. To see the launcher's help, use `08_docker run --help` instead.
