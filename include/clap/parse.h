#ifndef CLAP_PARSE_H
#define CLAP_PARSE_H

#include <clap/detail/input.h>
#include <clap/detail/nothrow.h>
#include <clap/detail/parse.h>
#include <clap/settings.h>

namespace clap {

/** Parse program's arguments
 *
 * @tparam Args
 * @tparam Settings
 * @param argc Count of arguments
 * @param argv Array of arguments
 * @returns Argument structure filled with parsed values
 *
 */
template <typename Args, settings Settings = settings{}>
parse_result<Args> parse(int argc, const char *const *argv) noexcept(nothrow_parseable<Args, Settings>) {
    return detail::parse_input<Args, Settings>(detail::token_cursor{argc, argv});
}

} // namespace clap

#endif
