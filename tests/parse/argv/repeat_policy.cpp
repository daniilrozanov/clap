#include "../support.hpp"
namespace {
constexpr clap::settings options{.on_repeat = clap::repeat_policy::error};
struct Args {
    [[ = clap::long_arg("value"), = clap::long_arg("alias") ]] int value = 1;
    bool operator==(const Args &) const = default;
};
struct Override {
    [[ = clap::long_arg("value"), = clap::on_repeat(clap::repeat_policy::last_wins) ]] int value =
        1;
    bool operator==(const Override &) const = default;
};
} // namespace
TEST_CASE("repeat policy is shared by aliases", "[parse][stage13][policy]") {
    parse_test::success<Args, options>(Args{2}, {"app", "--value", "2"});
    parse_test::error<Args, options>({"app", "--value", "2", "--alias", "3"},
                                     clap::parse_errc::repeated_argument, 3, "alias");
}
TEST_CASE("field policy overrides global repeat policy", "[parse][stage13][policy]") {
    parse_test::success<Override, options>(Override{3}, {"app", "--value", "2", "--value", "3"});
}
