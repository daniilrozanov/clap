#include "../support.hpp"
#include <vector>
namespace {
struct Args {
    std::string image;
    [[= clap::remainder]] std::vector<std::string> tail = {"default"};
    bool operator==(const Args &) const = default;
};
struct Raw {
    [[= clap::remainder]] std::vector<std::string> tail = {"default"};
    bool operator==(const Raw &) const = default;
};
} // namespace
TEST_CASE("remainder captures without interpreting tokens", "[parse][stage15][remainder]") {
    parse_test::success(Args{"image", {}}, {"app", "image"});
    parse_test::success(Args{"image", {"--", "--help", "a=b", ""}},
                        {"app", "image", "--", "--help", "a=b", ""});
    parse_test::success(Args{"image", {"--help"}}, {"app", "--", "image", "--help"});
    parse_test::success(Raw{{"--help"}}, {"app", "--help"});
}
