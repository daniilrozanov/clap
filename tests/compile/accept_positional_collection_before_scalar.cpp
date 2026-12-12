#include <clap/parse.h>

#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

struct Args {
    std::vector<int> values;
    int tail;
};

auto probe() { return clap::parse<Args>(0, nullptr); }

enum class mode : unsigned {
    copy,
    move
};

struct mixed_suffix {
    std::string_view root;
    [[= clap::long_arg]] std::optional<int> limit;
    unsigned revision;
    [[= clap::delimiter("::")]] std::vector<std::string> sources = {"default"};
    mode action;
    [[= clap::long_arg]] std::vector<int> tags;
    std::string destination;
    [[= clap::short_arg('q')]] bool quiet;
    double weight;
};

auto probe_mixed_suffix(int argc, const char *const *argv) { return clap::parse<mixed_suffix>(argc, argv); }

struct optional_prefix {
    std::string root;
    [[= clap::long_arg]] std::vector<int> tags;
    std::optional<unsigned> revision;
    [[= clap::long_arg]] int count;
    std::string label = "default";
    [[= clap::no_delim]] std::vector<std::string> sources;
    [[= clap::long_arg]] std::optional<std::string> output;
};

auto probe_optional_prefix(int argc, const char *const *argv) { return clap::parse<optional_prefix>(argc, argv); }

struct branch {
    std::string workspace;
    [[= clap::long_arg]] bool quiet;
    [[= clap::subcommand]] std::variant<mixed_suffix, optional_prefix> command;
};

struct root {
    [[= clap::long_arg]] std::vector<std::string> config;
    unsigned session;
    [[= clap::subcommand]] std::variant<std::monostate, branch, Args> command;
    [[= clap::long_arg]] std::optional<unsigned> limit;
};

auto probe_nested_commands(int argc, const char *const *argv) { return clap::parse<root>(argc, argv); }

struct minimum_suffix {
    [[= clap::min_items(2)]] std::vector<std::string> sources;
    std::string destination;
};

struct minimum_prefix {
    std::optional<int> first;
    int second = 0;
    [[= clap::min_items(1)]] std::vector<bool> values;
};

auto probe_minimum_suffix(int argc, const char *const *argv) { return clap::parse<minimum_suffix>(argc, argv); }
auto probe_minimum_prefix(int argc, const char *const *argv) { return clap::parse<minimum_prefix>(argc, argv); }
