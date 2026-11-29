#include "../support.hpp"
namespace {
struct Args {
    std::string first;
    [[ = clap::long_arg("quiet"), = clap::short_arg('q') ]] bool quiet = false;
    std::string second;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("flag position does not change positional order", "[parse][stage07][mixed]") {
    const Args expected{"a", true, "b"};
    parse_test::success(expected, {"app", "--quiet", "a", "b"});
    parse_test::success(expected, {"app", "a", "--quiet", "b"});
    parse_test::success(expected, {"app", "a", "b", "--quiet"});
    parse_test::success(expected, {"app", "-q", "a", "b"});
    parse_test::success(expected, {"app", "a", "-q", "b"});
    parse_test::success(expected, {"app", "a", "b", "-q"});
}

TEST_CASE("multiple flags may surround positional arguments", "[parse][stage07][mixed]") {
    struct Flags {
        [[= clap::short_arg('a')]] bool alpha = false;
        std::string first;
        std::string second;
        [[= clap::long_arg("beta")]] bool beta = false;
        bool operator==(const Flags &) const = default;
    };
    parse_test::success(Flags{true, "x", "y", true}, {"app", "-a", "x", "--beta", "y"});
    parse_test::success(Flags{true, "x", "y", true}, {"app", "x", "-a", "y", "--beta"});
}
