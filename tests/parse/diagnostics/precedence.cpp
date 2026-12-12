#include "../support.hpp"

namespace {
struct Strict {
    [[ = clap::long_arg("number"), = clap::short_arg('n'), = clap::on_repeat(clap::repeat_policy::error) ]] int number =
        0;
};
struct Constants {
    [[ = clap::long_arg("preset", 3), = clap::long_arg("alias", 4),
       = clap::on_repeat(clap::repeat_policy::error) ]] int value = 0;
};
} // namespace

TEST_CASE("value availability precedes repetition and repetition precedes conversion", "[parse][diagnostics]") {
    parse_test::error<Strict>({"app", "--number", "1", "--number"}, clap::parse_errc::missing_value, 3, "number");
    parse_test::error<Strict>({"app", "--number", "1", "-n"}, clap::parse_errc::missing_value, 3, "n");
    parse_test::error<Strict>({"app", "--number", "1", "--number", "bad"}, clap::parse_errc::repeated_argument, 3,
                              "number");
    parse_test::error<Strict>({"app", "--number", "1", "--number=bad"}, clap::parse_errc::repeated_argument, 3,
                              "number");
    parse_test::error<Strict>({"app", "--number", "1", "-nbad"}, clap::parse_errc::repeated_argument, 3, "n");
}

TEST_CASE("constant syntax errors precede repetition rejection", "[parse][diagnostics]") {
    parse_test::error<Constants>({"app", "--preset", "--alias=bad"}, clap::parse_errc::unexpected_value, 2, "alias");
    parse_test::error<Constants>({"app", "--preset", "--alias="}, clap::parse_errc::unexpected_value, 2, "alias");
    parse_test::error<Constants>({"app", "--preset", "--alias"}, clap::parse_errc::repeated_argument, 2, "alias");
}

TEST_CASE("missing requirements follow declaration order across field roles", "[parse][diagnostics]") {
    struct NamedFirst {
        [[= clap::long_arg]] int zulu;
        std::string alpha;
    };
    struct PositionalFirst {
        std::string zulu;
        [[= clap::long_arg]] int alpha;
    };
    parse_test::error<NamedFirst>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt, "zulu");
    parse_test::error<NamedFirst>({"app", "--zulu", "1"}, clap::parse_errc::missing_required_argument, std::nullopt,
                                  "alpha");
    parse_test::error<PositionalFirst>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt, "zulu");
    parse_test::error<PositionalFirst>({"app", "data"}, clap::parse_errc::missing_required_argument, std::nullopt,
                                       "alpha");
}

TEST_CASE("missing child requirements precede missing parent requirements", "[parse][diagnostics]") {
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
    parse_test::error<Root>({"app", "middle", "leaf"}, clap::parse_errc::missing_required_argument, std::nullopt,
                            "leaf_value");
    parse_test::error<Root>({"app", "middle", "leaf", "--leaf-value", "1"}, clap::parse_errc::missing_required_argument,
                            std::nullopt, "middle_value");
    parse_test::error<Root>({"app", "middle", "--middle-value", "1", "leaf", "--leaf-value", "1"},
                            clap::parse_errc::missing_required_argument, std::nullopt, "root_value");
}

TEST_CASE("vector minima follow declaration order and child before parent requirements",
          "[parse][diagnostics][min_items]") {
    struct Copy {
        [[= clap::long_arg]] int named;
        std::string prefix;
        [[= clap::min_items(2)]] std::vector<std::string> sources;
        [[= clap::long_arg]] int later;
        std::string destination;
    };
    parse_test::error<Copy>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt, "named");
    parse_test::error<Copy>({"app", "--named", "1"}, clap::parse_errc::missing_required_argument, std::nullopt,
                            "prefix");
    parse_test::error<Copy>({"app", "--named", "1", "p", "a"}, clap::parse_errc::missing_required_argument,
                            std::nullopt, "sources");
    parse_test::error<Copy>({"app", "--named", "1", "p", "a,b"}, clap::parse_errc::missing_required_argument,
                            std::nullopt, "later");
    struct Root {
        [[= clap::long_arg]] int parent;
        [[= clap::subcommand]] std::variant<Copy> command;
    };
    parse_test::error<Root>({"app", "copy", "--named", "1", "p"}, clap::parse_errc::missing_required_argument,
                            std::nullopt, "sources");
    parse_test::error<Root>({"app", "copy", "--named", "1", "--later", "2", "p", "a,b", "out"},
                            clap::parse_errc::missing_required_argument, std::nullopt, "parent");
}
