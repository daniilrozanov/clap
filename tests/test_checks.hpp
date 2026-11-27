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
        fn(std::meta::nonstatic_data_members_of(type, std::meta::access_context::current()) |
           std::ranges::to<std::vector<argument>>());
        return true;
    } catch (const std::meta::exception &) {
        return false;
    }
}

consteval bool valid_positional(std::meta::info type) {
    return accepts(type, [](const auto &args) {
        clap::detail::validate_positional_multiargs(args);
    });
}

consteval bool valid_optional(std::meta::info type) {
    return accepts(type, [](const auto &args) {
        clap::detail::validate_optional_positional_args(args);
    });
}

consteval bool valid_short_names(std::meta::info type) {
    return accepts(type, [](const auto &args) {
        clap::detail::validate_short_names(args);
    });
}

consteval bool valid_long_names(std::meta::info type) {
    return accepts(type, [](const auto &args) {
        clap::detail::validate_long_names(args);
    });
}

consteval bool argument_matches(std::meta::info member,
                                clap::detail::argument::Kind kind,
                                clap::detail::argument::NamedSemantic named_semantic,
                                clap::detail::argument::Requirement requirement,
                                clap::detail::argument::Appearance appearance,
                                std::optional<char> shortname) {
    auto arg = clap::detail::argument(member);

    return arg.kind == kind && arg.named_semantic == named_semantic &&
           arg.requirement == requirement && arg.appearance == appearance &&
           arg.shortname == shortname;
}
