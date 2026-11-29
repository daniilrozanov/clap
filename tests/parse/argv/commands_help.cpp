#include "../support.hpp"
#include <variant>
namespace {
struct[[ = clap::command_name("remove"), = clap::command_name("rm") ]] Remove {};
struct Args {
    [[= clap::long_arg("required")]] std::string required;
    [[= clap::subcommand]] std::variant<Remove> command;
};
} // namespace
TEST_CASE("child help bypasses parent missing required fields", "[parse][stage17][command][help]") {
    parse_test::argv_input input{"app", "rm", "--help"};
    auto result = clap::parse<Args>(input.argc(), input.argv());
    REQUIRE(result);
    REQUIRE(std::holds_alternative<clap::help_request>(*result));
    auto text = std::get<clap::help_request>(*result).text;
    CHECK(text.find("remove") != std::string_view::npos);
}
