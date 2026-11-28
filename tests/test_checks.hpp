#pragma once

#include <clap/clap.h>

#include <meta>
#include <optional>
#include <ranges>
#include <vector>

template <typename Fn>
consteval bool accepts(std::meta::info type, Fn fn) {
    using clap::detail::argument;

    try {
        std::vector<argument> fields;
        for (auto member :
             std::meta::nonstatic_data_members_of(type, std::meta::access_context::current()))
            fields.emplace_back(member);
        fn(fields);
        return true;
    } catch (const std::meta::exception &) {
        return false;
    }
}

consteval bool valid_positional(std::meta::info type) {
    return accepts(type,
                   [](const auto &args) { clap::detail::validate_positional_multiargs(args); });
}

consteval bool valid_optional(std::meta::info type) {
    return accepts(type,
                   [](const auto &args) { clap::detail::validate_optional_positional_args(args); });
}

consteval bool valid_short_names(std::meta::info type) {
    return accepts(type, [](const auto &args) { clap::detail::validate_short_names(args); });
}

consteval bool valid_long_names(std::meta::info type) {
    return accepts(type, [](const auto &args) { clap::detail::validate_long_names(args); });
}

consteval bool argument_matches(std::meta::info member, clap::detail::argument::Kind kind,
                                clap::detail::argument::Action action,
                                clap::detail::argument::Requirement requirement,
                                clap::detail::argument::Appearance appearance,
                                std::optional<char> shortname) {
    auto arg = clap::detail::argument(member);

    const auto actual_action =
        arg.names.empty() ? clap::detail::argument::Action::None : arg.names.front().action;
    std::optional<char> actual_shortname;
    for (const auto &name : arg.names)
        if (name.is_short) {
            actual_shortname = name.name.front();
            break;
        }
    return arg.kind == kind && actual_action == action && arg.requirement == requirement &&
           arg.appearance == appearance && actual_shortname == shortname;
}
