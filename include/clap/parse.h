#ifndef CLAP_PARSE_H
#define CLAP_PARSE_H

#include <clap/detail/input.h>
#include <clap/detail/nothrow.h>
#include <clap/detail/parse.h>
#include <clap/settings.h>

#include <cstddef>
#include <span>
#include <string_view>

namespace clap {

/** Parse program's arguments
 *
 * @tparam Args
 * @tparam Settings
 * @param argc Count of arguments
 * @param argv Array of arguments
 *
 */
template <typename Args, settings Settings = settings{}>
parse_result<Args> parse(int argc, const char *const *argv) noexcept(nothrow_parseable<Args, Settings>) {
    return detail::parse_input<Args, Settings>(detail::token_cursor{detail::argv_source{argc, argv}, std::size_t{1}});
}

// The span contains argument tokens only; error context may borrow their bytes.
template <typename Args, settings Settings = settings{}>
parse_result<Args> parse(std::span<const std::string_view> arguments) noexcept(nothrow_parseable<Args, Settings>) {
    return detail::parse_input<Args, Settings>(detail::token_cursor{detail::span_source{arguments}, std::size_t{0}});
}

} // namespace clap

#endif
