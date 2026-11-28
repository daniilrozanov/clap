#ifndef CLAP_SETTINGS_H
#define CLAP_SETTINGS_H

#include <clap/annotations.h>

#include <cstddef>
#include <initializer_list>
#include <meta>
#include <string_view>

namespace clap {

namespace detail {

// Represent one explicit, action-free short or long spelling for a built-in request.
struct builtin_name {
    bool is_short;
    char short_name = '\0';
    static_text long_name{};

    // Reject inferred names where built-in requests require explicit spellings.
    template <annotation_kind Kind>
    consteval builtin_name(name_factory<Kind>) : is_short(Kind == annotation_kind::short_name) {
        reject("clap: built-in names require explicit names without actions", ^^builtin_name);
    }

    // Convert explicit option annotations into structural built-in names, rejecting actions.
    consteval builtin_name(annotation value) : is_short(value.kind == annotation_kind::short_name) {
        if ((value.kind != annotation_kind::short_name &&
             value.kind != annotation_kind::long_name) ||
            value.inferred || value.constant != std::meta::info{})
            reject("clap: built-in names require explicit names without actions", ^^builtin_name);
        short_name = value.letter;
        long_name = value.text;
    }
};

// Hold a statically stored list of built-in request names in structural settings.
struct builtin_names {
    const builtin_name *data;
    std::size_t size;

    // Promote the name list to static storage before retaining pointers in structural settings.
    consteval builtin_names(std::initializer_list<builtin_name> values)
        : data(std::define_static_array(values).data()), size(values.size()) {}
};

// Distinguish disabled version reporting from configured text, including an empty string.
struct version_text {
    bool configured = false;
    static_text value{};

    constexpr version_text() = default;

    // Enable version reporting and preserve its configured text in static storage.
    consteval version_text(std::string_view text) : configured(true), value(text) {}

    // Preserve the full literal length when configuring version text.
    template <std::size_t N>
    consteval version_text(const char (&text)[N]) : version_text(std::string_view{text, N - 1}) {}
};

} // namespace detail

// Configure compile-time policies and built-in requests for a parse invocation's command tree.
struct settings {
    repeat_policy on_repeat = repeat_policy::last_wins;
    bool negative_names = false;
    bool help = true;
    detail::builtin_names help_names{short_arg('h'), long_arg("help")};
    detail::version_text version{};
    detail::builtin_names version_names{long_arg("version")};
};

} // namespace clap

#endif
