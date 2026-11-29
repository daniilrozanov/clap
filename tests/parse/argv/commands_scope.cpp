#include "../support.hpp"
#include <variant>
namespace {
struct Child {
    [[= clap::long_arg("verbose")]] bool verbose = false;
    bool operator==(const Child &) const = default;
};
struct Args {
    [[= clap::long_arg("verbose")]] bool verbose = false;
    [[= clap::subcommand]] std::variant<Child> command;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("command selection switches option namespace", "[parse][stage17][command]") {
    parse_test::success(Args{true, Child{false}}, {"app", "--verbose", "child"});
    parse_test::success(Args{false, Child{true}}, {"app", "child", "--verbose"});
}
