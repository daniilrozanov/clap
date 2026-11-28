#include <clap/clap.h>

// clang-format off
enum class Format {
    Text = 1,
    Plain = 1,
    Lower [[=clap::enum_name("text")]] = 1,
    Json [[=clap::enum_name("json")]] = 2,
    Usage [[=clap::enum_name("help")]] = 3,
};
enum class Encoding {
    Utf8 [[=clap::enum_name("json")]],
};
struct Args {
    [[=clap::long_arg]] Format format = Format::Text;
    [[=clap::long_arg]] Encoding encoding = Encoding::Utf8;
    [[=clap::long_arg]] bool json;
};
// clang-format on

auto probe() { return clap::parse<Args>(std::span<const std::string_view>{}); }
