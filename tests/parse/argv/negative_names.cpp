#include "../support.hpp"
namespace {
constexpr clap::settings enabled{.negative_names = true};
struct Args {
    [[ = clap::long_arg("color"), = clap::long_arg("colour") ]] bool color = true;
    bool operator==(const Args &) const = default;
};
struct Override {
    [[ = clap::long_arg("color"), = clap::negative_names(false) ]] bool color = true;
    bool operator==(const Override &) const = default;
};
} // namespace
TEST_CASE("negative names are generated only when enabled", "[parse][stage13][policy]") {
    parse_test::error<Args>({"app", "--no-color"}, clap::parse_errc::unknown_option, 1, "no-color");
    parse_test::success<Args, enabled>(Args{false}, {"app", "--no-color"});
    parse_test::success<Args, enabled>(Args{false}, {"app", "--no-colour"});
}
TEST_CASE("field negative names override global policy", "[parse][stage13][policy]") {
    parse_test::error<Override, enabled>({"app", "--no-color"}, clap::parse_errc::unknown_option, 1,
                                         "no-color");
}
