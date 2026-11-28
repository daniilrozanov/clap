#include <clap/clap.h>

struct RemoveFile {};
struct Remove_File {};
// clang-format off
struct Root {
    [[=clap::subcommand]] std::variant<RemoveFile, Remove_File> command;
};
// clang-format on

auto probe() { return clap::parse<Root>(0, nullptr); }
