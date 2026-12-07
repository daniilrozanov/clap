#include <clap/annotations.h>

#include <meta>
#include <string_view>

// clang-format off
struct Args {
    [[=clap::long_arg("output", "a\0b"), =clap::description("Output file.")]]
    int value;
};
// clang-format on

static_assert(clap::short_arg('v').letter == 'v');
static_assert(clap::long_arg("output").text.view() == "output");
static_assert(clap::on_repeat(clap::repeat_policy::error).repetition == clap::repeat_policy::error);
static_assert(clap::negative_names(true).enabled);
static_assert(clap::delimiter("::").text.view() == "::");
static_assert(clap::delimiter(std::string_view{";"}).text.view() == ";");
static_assert(clap::delimiter(clap::no_delim).text.view().empty());
static_assert(clap::delimiter("").text.view().empty());
static_assert(clap::delimiter("a\0b").text.view() == std::string_view{"a\0b", 3});
static_assert([] consteval {
    const auto values = std::meta::annotations_of(^^Args::value);
    const auto name = std::meta::extract<clap::detail::annotation>(values[0]);
    const auto text = std::meta::extract<clap::detail::static_text>(name.constant);
    return text.view() == std::string_view{"a\0b", 3};
}());
