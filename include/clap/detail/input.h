#ifndef CLAP_DETAIL_INPUT_H
#define CLAP_DETAIL_INPUT_H

#include <cstddef>
#include <span>
#include <string_view>

namespace clap::detail {

// Views borrow input bytes; indices always refer to the original input.
struct token_ref {
    std::string_view text;
    std::size_t argument_index;
};

// TODO: simplify, there is no need in that level of abstraction
struct argv_source {
    int argc;
    const char *const *argv;

    std::size_t size() const { return argc > 0 ? static_cast<std::size_t>(argc) : 0; }
    std::string_view operator[](std::size_t index) const { return argv[index]; }
};

struct span_source {
    std::span<const std::string_view> arguments;

    std::size_t size() const { return arguments.size(); }
    std::string_view operator[](std::size_t index) const { return arguments[index]; }
};

// Shared by scopes and value acquisition: consumed values never re-enter token classification.
template <typename Source>
struct token_cursor {
    Source source;
    std::size_t position;
    bool recognize = true;

    bool empty() const { return position >= source.size(); }
    token_ref take() {
        const auto index = position++;
        return {source[index], index};
    }
};

} // namespace clap::detail

#endif
