#include "../support.hpp"
#include <variant>

namespace {
constexpr clap::settings configured{.on_repeat = clap::repeat_policy::error,
                                    .negative_names = true,
                                    .help_names = {clap::long_arg("usage")},
                                    .version = "root version"};
struct Child {
    [[= clap::long_arg("color")]] bool color = true;
    [[ = clap::long_arg("value"), = clap::on_repeat(clap::repeat_policy::last_wins) ]] int value =
        0;
    [[= clap::long_arg("strict")]] int strict = 0;
    [[ = clap::long_arg("local"), = clap::negative_names(false) ]] bool local = true;
    bool operator==(const Child &) const = default;
};
struct Root {
    [[= clap::subcommand]] std::variant<Child> command;
    bool operator==(const Root &) const = default;
};
} // namespace

TEST_CASE("global settings and field overrides apply inside children",
          "[parse][stage17][command][settings]") {
    parse_test::success<Root, configured>(
        Root{Child{false, 2, 0, true}},
        {"app", "child", "--no-color", "--value", "1", "--value", "2"});
    parse_test::error<Root, configured>({"app", "child", "--strict", "1", "--strict", "2"},
                                        clap::parse_errc::repeated_argument, 4, "strict");
    parse_test::error<Root, configured>({"app", "child", "--no-local"},
                                        clap::parse_errc::unknown_option, 2, "no-local");
}

TEST_CASE("custom help propagates but version lookup stays at root",
          "[parse][stage17][command][settings]") {
    parse_test::help<Root, configured>({"app", "child", "--usage"});
    parse_test::error<Root, configured>({"app", "child", "--help"},
                                        clap::parse_errc::unknown_option, 2, "help");
    parse_test::version<Root, configured>({"app", "--version", "child"}, "root version");
    parse_test::error<Root, configured>({"app", "child", "--version"},
                                        clap::parse_errc::unknown_option, 2, "version");
}
