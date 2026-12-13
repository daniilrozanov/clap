#ifndef CLAP_DETAIL_HELP_H
#define CLAP_DETAIL_HELP_H

#include <clap/detail/schema.h>
#include <clap/detail/utils.h>

#include <string>
#include <string_view>

namespace clap::detail {

consteval static_text child_path(static_text parent, const schema &child) {
    return static_text{std::string(parent.view()) + " " + std::string(child.names().front().view())};
}

constexpr void append_help_block(std::string &text, std::string_view block) {
    if (block.empty())
        return;
    if (!text.empty())
        text += '\n';
    text += block;
    if (!text.ends_with('\n'))
        text += '\n';
}

} // namespace clap::detail

#endif
