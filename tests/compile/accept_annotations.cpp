#include <clap/annotations.h>

#include <meta>
#include <string_view>

// clang-format off
struct Args {
    [[=clap::long_arg("output", "a\0b"), =clap::description("Output file.")]]
    int value;
};
struct Flattened {
    [[=clap::flatten]] Args nested;
};
// clang-format on

static_assert(clap::short_arg('v').letter == 'v');
static_assert(clap::help_heading("a\0b").text.view() == std::string_view{"a\0b", 3});
static_assert(clap::help_heading(std::string_view{"a\0b", 3}).text.view() == std::string_view{"a\0b", 3});
template <typename... T>
concept heading_arguments = requires(T... values) { clap::help_heading(values...); };
static_assert(!heading_arguments<>);
static_assert(!heading_arguments<int>);
static_assert(!heading_arguments<std::string_view, std::string_view>);
static_assert(std::meta::extract<clap::detail::annotation>(std::meta::annotations_of(^^Flattened::nested).front())
                  .kind == clap::detail::annotation_kind::flatten);
static_assert(clap::long_arg("output").text.view() == "output");
static_assert(clap::on_repeat(clap::repeat_policy::error).repetition == clap::repeat_policy::error);
static_assert(clap::negative_names(true).enabled);
static_assert(clap::delimiter(":").text.view() == ":");
static_assert(clap::delimiter(std::string_view{";"}).text.view() == ";");
static_assert(clap::delimiter(clap::no_delim).text.view().empty());
static_assert(clap::delimiter("").text.view().empty());
static_assert(clap::delimiter("\0").text.view() == std::string_view{"\0", 1});
static_assert(clap::min_items(0).minimum == 0);
static_assert(clap::min_items(2u).minimum == 2);
static_assert(clap::min_items(std::size_t{3}).minimum == 3);
template <typename T>
concept minimum_argument = requires(T value) { clap::min_items(value); };
static_assert(!minimum_argument<double>);
static_assert(!minimum_argument<const char *>);
static_assert([] consteval {
    const auto values = std::meta::annotations_of(^^Args::value);
    const auto name = std::meta::extract<clap::detail::annotation>(values[0]);
    const auto &text = std::meta::extract<const char (&)[4]>(name.constant);
    return std::string_view{text, 4} == std::string_view{"a\0b", 4};
}());
