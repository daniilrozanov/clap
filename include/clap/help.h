#ifndef CLAP_HELP_H
#define CLAP_HELP_H

#include <clap/settings.h>

#include <string>

namespace clap {

/**
 * Generate an owned help string for an argument structure.
 *
 * @tparam Args Command's argument structure.
 * @param options Settings used to describe the command.
 * @returns The generated help text.
 *
 * @note Planned interface only.
 * The implementation is deferred.
 */
template <typename Args>
std::string make_help_string(settings options = {});
// TODO: Implement the body using the detail help helpers with settings supplied as a function argument.

} // namespace clap

#endif
