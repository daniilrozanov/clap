#ifndef CLAP_DETAIL_INPUT_H
#define CLAP_DETAIL_INPUT_H

#include <cstddef>
#include <string_view>

namespace clap::detail {

// Views borrow input bytes; indices always refer to the original input.
struct token_ref {
    std::string_view text;
    std::size_t argument_index;
};

// Shared by scopes and value acquisition: consumed values never re-enter token classification.
struct token_cursor {
    int argc;
    const char *const *argv;
    std::size_t position = 1;
    bool recognize = true;

    bool empty() const { return argc <= 0 || position >= static_cast<std::size_t>(argc); }
    token_ref take() {
        const auto index = position++;
        return {argv[index], index};
    }
};

} // namespace clap::detail

#endif
