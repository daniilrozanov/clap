#include "support.hpp"

namespace diagnostic_test {
namespace {
using enum clap::parse_errc;

constexpr auto missing = expect(missing_required_argument);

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
    diagnostic<Strict>({"app", "--number", "1", "--number"}, expect(missing_value, at(3, "--number")), {"'--number'"});
    diagnostic<Strict>({"app", "--number", "1", "-n"}, expect(missing_value, at(3, "-n", 1)), {"'-n'"});
    diagnostic<Strict>({"app", "--number", "1", "--number", "bad"}, expect(repeated_argument, at(3, "--number")),
                       {"'--number'"});
    diagnostic<Strict>({"app", "--number", "1", "--number=bad"}, expect(repeated_argument, at(3, "--number=bad", 0, 8)),
                       {"'--number'"});
    diagnostic<Strict>({"app", "--number", "1", "-nbad"}, expect(repeated_argument, at(3, "-nbad", 1, 1)), {"'-n'"});
}

TEST_CASE("constant syntax errors precede repetition rejection", "[parse][diagnostics]") {
    diagnostic<Constants>({"app", "--preset", "--alias=bad"}, expect(unexpected_value, at(2, "--alias=bad", 8)),
                          {"'--alias'"});
    diagnostic<Constants>({"app", "--preset", "--alias="}, expect(unexpected_value, at(2, "--alias=", 8)),
                          {"'--alias'"});
    diagnostic<Constants>({"app", "--preset", "--alias"}, expect(repeated_argument, at(2, "--alias")), {"'--alias'"});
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
    diagnostic<NamedFirst>({"app"}, missing, {"'--zulu'"});
    diagnostic<NamedFirst>({"app", "--zulu", "1"}, missing, {"'ALPHA'"});
    diagnostic<PositionalFirst>({"app"}, missing, {"'ZULU'"});
    diagnostic<PositionalFirst>({"app", "data"}, missing, {"'--alpha'"});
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
    diagnostic<Root>({"app", "middle", "leaf"}, missing, {"'--leaf-value'"});
    diagnostic<Root>({"app", "middle", "leaf", "--leaf-value", "1"}, missing, {"'--middle-value'"});
    diagnostic<Root>({"app", "middle", "--middle-value", "1", "leaf", "--leaf-value", "1"}, missing,
                     {"'--root-value'"});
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
    diagnostic<Copy>({"app"}, missing, {"'--named'"});
    diagnostic<Copy>({"app", "--named", "1"}, missing, {"'PREFIX'"});
    diagnostic<Copy>({"app", "--named", "1", "p", "a"}, too_few(1), {"'SOURCES'"});
    diagnostic<Copy>({"app", "--named", "1", "p", "a,b"}, missing, {"'--later'"});
    struct Root {
        [[= clap::long_arg]] int parent;
        [[= clap::subcommand]] std::variant<Copy> command;
    };
    diagnostic<Root>({"app", "copy", "--named", "1", "p"}, too_few(0), {"'SOURCES'"});
    diagnostic<Root>({"app", "copy", "--named", "1", "--later", "2", "p", "a,b", "out"}, missing, {"'--parent'"});
}
} // namespace diagnostic_test
