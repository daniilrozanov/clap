#include "../support.hpp"

namespace {
struct Strict {
    [[
        = clap::long_arg("number"), = clap::short_arg('n'),
        = clap::on_repeat(clap::repeat_policy::error)
    ]] int number = 0;
};
struct Constants {
    [[
        = clap::long_arg("preset", 3), = clap::long_arg("alias", 4),
        = clap::on_repeat(clap::repeat_policy::error)
    ]] int value = 0;
};
} // namespace

TEST_CASE("value availability precedes repetition and repetition precedes conversion",
          "[parse][stage13][diagnostics]") {
    parse_test::equivalent_error<Strict>({"app", "--number", "1", "--number"},
                                         clap::parse_errc::missing_value, 3, "number");
    parse_test::equivalent_error<Strict>({"app", "--number", "1", "-n"},
                                         clap::parse_errc::missing_value, 3, "n");
    parse_test::equivalent_error<Strict>({"app", "--number", "1", "--number", "bad"},
                                         clap::parse_errc::repeated_argument, 3, "number");
    parse_test::equivalent_error<Strict>({"app", "--number", "1", "--number=bad"},
                                         clap::parse_errc::repeated_argument, 3, "number");
    parse_test::equivalent_error<Strict>({"app", "--number", "1", "-nbad"},
                                         clap::parse_errc::repeated_argument, 3, "n");
}

TEST_CASE("constant syntax errors precede repetition rejection", "[parse][stage13][diagnostics]") {
    parse_test::equivalent_error<Constants>({"app", "--preset", "--alias=bad"},
                                            clap::parse_errc::unexpected_value, 2, "alias");
    parse_test::equivalent_error<Constants>({"app", "--preset", "--alias="},
                                            clap::parse_errc::unexpected_value, 2, "alias");
    parse_test::equivalent_error<Constants>({"app", "--preset", "--alias"},
                                            clap::parse_errc::repeated_argument, 2, "alias");
}

TEST_CASE("missing requirements follow declaration order across field roles",
          "[parse][stage07][diagnostics]") {
    struct NamedFirst {
        [[= clap::long_arg]] int zulu;
        std::string alpha;
    };
    struct PositionalFirst {
        std::string zulu;
        [[= clap::long_arg]] int alpha;
    };
    parse_test::equivalent_error<NamedFirst>({"app"}, clap::parse_errc::missing_required_argument,
                                             std::nullopt, "zulu");
    parse_test::equivalent_error<NamedFirst>(
        {"app", "--zulu", "1"}, clap::parse_errc::missing_required_argument, std::nullopt, "alpha");
    parse_test::equivalent_error<PositionalFirst>(
        {"app"}, clap::parse_errc::missing_required_argument, std::nullopt, "zulu");
    parse_test::equivalent_error<PositionalFirst>(
        {"app", "data"}, clap::parse_errc::missing_required_argument, std::nullopt, "alpha");
}

TEST_CASE("missing child requirements precede missing parent requirements",
          "[parse][stage17][diagnostics]") {
    struct Leaf {
        [[= clap::long_arg]] int leaf_value;
    };
    struct Middle {
        [[= clap::long_arg]] int middle_value;
        [[= clap::subcommand]] std::variant<Leaf> command;
    };
    struct Root {
        [[= clap::long_arg]] int root_value;
        [[= clap::subcommand]] std::variant<Middle> command;
    };
    parse_test::equivalent_error<Root>({"app", "middle", "leaf"},
                                       clap::parse_errc::missing_required_argument, std::nullopt,
                                       "leaf_value");
    parse_test::equivalent_error<Root>({"app", "middle", "leaf", "--leaf-value", "1"},
                                       clap::parse_errc::missing_required_argument, std::nullopt,
                                       "middle_value");
    parse_test::equivalent_error<Root>(
        {"app", "middle", "--middle-value", "1", "leaf", "--leaf-value", "1"},
        clap::parse_errc::missing_required_argument, std::nullopt, "root_value");
}
