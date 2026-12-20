#pragma once

#include <clap/clap.h>
#include <clap/detail/schema.h>

#include <algorithm>
#include <meta>
#include <optional>

consteval bool accepts(std::meta::info type, clap::settings options = {}) {
    try {
        static_cast<void>(clap::detail::schema{type, options});
        return true;
    } catch (const std::meta::exception &) {
        return false;
    }
}

consteval bool argument_matches(std::meta::info member, clap::detail::field_kind kind,
                                std::optional<clap::detail::binding_action> action, bool required,
                                clap::detail::receiver_shape shape, std::optional<char> shortname) {
    const clap::detail::schema command{std::meta::parent_of(member)};
    const auto members =
        std::meta::nonstatic_data_members_of(std::meta::parent_of(member), std::meta::access_context::unchecked());
    const auto &field = command.fields()[std::ranges::find(members, member) - members.begin()];
    const auto bindings = command.bindings(field);
    const auto actual_action = bindings.empty() ? std::nullopt : std::optional{bindings.front().action};
    std::optional<char> actual_shortname;
    for (const auto &name : bindings)
        if (name.is_short) {
            actual_shortname = name.name.view().front();
            break;
        }
    return field.kind == kind && actual_action == action && field.required == required && field.shape == shape &&
           actual_shortname == shortname;
}
