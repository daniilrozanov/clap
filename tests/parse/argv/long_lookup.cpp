#include "../support.hpp"
namespace {
struct Args {
    [[ = clap::long_arg("Log.Level"), = clap::long_arg("log_level") ]] bool value = false;
    bool operator==(const Args &) const = default;
};
} // namespace
TEST_CASE("explicit long names are matched exactly", "[parse][stage04][lookup]") {
    parse_test::success(Args{true}, {"app", "--Log.Level"});
    parse_test::success(Args{true}, {"app", "--log_level"});
    for (auto name : {"--log.level", "--Log", "--log-level"}) {
        INFO("name: " << name);
        parse_test::error<Args>({"app", name}, clap::parse_errc::unknown_option, 1, name);
    }
}
