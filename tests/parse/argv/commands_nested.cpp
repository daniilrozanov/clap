#include "../support.hpp"
#include <variant>
namespace {
struct Grandchild {
    int value;
    bool operator==(const Grandchild &) const = default;
};
struct Child {
    [[= clap::subcommand]] std::variant<Grandchild> command;
    bool operator==(const Child &) const = default;
};
struct Args {
    [[= clap::subcommand]] std::variant<Child> command;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("nested commands share the input cursor", "[parse][stage17][command]") {
    parse_test::success(Args{Child{Grandchild{42}}}, {"app", "child", "grandchild", "42"});
}
TEST_CASE("nested conversion error uses original argv index", "[parse][stage17][command]") {
    parse_test::error<Args>({"app", "child", "grandchild", "bad"}, clap::parse_errc::invalid_value,
                            3, "value");
}
