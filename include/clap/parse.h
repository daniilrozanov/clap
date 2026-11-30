#ifndef CLAP_PARSE_H
#define CLAP_PARSE_H

#include <clap/annotations.h>
#include <clap/argument.h>
#include <clap/detail/conversion.h>
#include <clap/detail/help.h>
#include <clap/detail/input.h>
#include <clap/detail/schema.h>
#include <clap/settings.h>

#include <array>
#include <concepts>
#include <cstddef>
#include <expected>
#include <limits>
#include <meta>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace clap {

// Represent a terminal help outcome whose generated text has static lifetime.
struct help_request {
    std::string_view text;
};

// Represent a terminal version outcome with its own copy of the configured text.
struct version_request {
    std::string text;
};

enum class parse_errc {
    unknown_option,
    missing_value,
    unexpected_value,
    invalid_value,
    repeated_argument,
    unexpected_argument,
    unknown_command,
    missing_required_argument,
    missing_command,
};

struct parse_error {
    parse_errc code;
    std::string message;
    std::optional<std::size_t> argument_index;
};

template <typename Args>
using parse_result = std::expected<std::variant<Args, help_request, version_request>, parse_error>;

namespace detail {

// Structural, stable metadata for expansion statements, never a runtime interpreter table.
struct parse_binding {
    bool is_short;
    static_text name;
    argument::Action action;
    std::meta::info constant;
};

consteval auto parse_bindings(std::meta::info member, settings options) {
    std::vector<parse_binding> result;
    for (const auto &name : argument(member, options).names)
        result.push_back({name.is_short, static_text{name.name}, name.action, name.constant});
    return std::define_static_array(result);
}

struct parse_field {
    std::meta::info member;
    std::size_t index;
    std::size_t position;
};

template <typename Args, settings Options>
consteval auto parse_fields() {
    constexpr auto count =
        std::meta::nonstatic_data_members_of(^^Args, std::meta::access_context::unchecked()).size();
    std::array<parse_field, count> result{};
    if constexpr (count != 0) {
        std::size_t index = 0;
        std::size_t position = 0;
        for (const auto &field : collect_schema_fields(^^Args, Options)) {
            result[index] = {field.member, index, position};
            ++index;
            if (field.kind != argument::Kind::Named)
                ++position;
        }
    }
    return result;
}

template <typename Args, settings Options>
struct scope_state {
    static constexpr auto fields = parse_fields<Args, Options>();
    std::array<bool, fields.size()> seen{};
    std::size_t position = 0;
};

// Internal completion is separate from the Args storage, ready for terminal scope outcomes.
using scope_result =
    std::expected<std::variant<std::monostate, help_request, version_request>, parse_error>;

inline std::unexpected<parse_error> input_error(parse_errc code, std::string_view reason,
                                                std::string_view context,
                                                std::optional<std::size_t> index) {
    return std::unexpected(
        parse_error{code, std::string(reason) + ": " + std::string(context), index});
}

// Reset counters and raw tails after aggregate initialization, including active command storage.
template <typename Args, settings Options>
void reset_fields(Args &args) {
    template for (constexpr auto member :
                  std::define_static_array(std::meta::nonstatic_data_members_of(
                      ^^Args, std::meta::access_context::unchecked()))) {
        if constexpr (argument(member, Options).is_count_annotated) {
            args.[:member:] = 0;
        } else if constexpr (argument(member, Options).kind == argument::Kind::Remainder) {
            args.[:member:].clear();
        } else if constexpr (argument(member, Options).kind == argument::Kind::Selector) {
            std::visit(
                [](auto &child) {
                    using Child = std::remove_cvref_t<decltype(child)>;
                    if constexpr (!std::same_as<Child, std::monostate>)
                        reset_fields<Child, Options>(child);
                },
                args.[:member:]);
        }
    }
}

// Each specialization converts to the member's exact value type and splices direct access.
template <std::meta::info Member, settings Options, typename Args>
scope_result assign_text(Args &args, token_ref value, std::string_view context, bool &seen) {
    using T = [:argument(Member, Options).arg_type:];
    auto converted = convert_value<T>(value.text);
    if (!converted)
        return input_error(parse_errc::invalid_value, "Invalid value", context,
                           value.argument_index);
    if constexpr (argument(Member, Options).shape == receiver_shape::collection) {
        if (!seen)
            args.[:Member:].clear();
        args.[:Member:].push_back(std::move(*converted));
    } else {
        args.[:Member:] = std::move(*converted);
    }
    seen = true;
    return {};
}

template <std::meta::info Member, settings Options>
bool repeat_rejected(bool seen) {
    if constexpr (!argument(Member, Options).is_count_annotated &&
                  argument(Member, Options).shape != receiver_shape::collection &&
                  argument(Member, Options).on_repeat == repeat_policy::error)
        return seen;
    return false;
}

// Consumption belongs to a spelling, not a field. Zero-value names keep scanning short groups.
template <std::meta::info Member, parse_binding Binding, settings Options, typename Args,
          typename Source>
scope_result apply_binding(Args &args, token_cursor<Source> &cursor, token_ref option,
                           std::optional<token_ref> attached, bool &seen) {
    constexpr auto context = Binding.name.view();
    if constexpr (Binding.action == argument::Action::Value) {
        if (!attached && cursor.empty())
            return input_error(parse_errc::missing_value, "Missing value", context,
                               option.argument_index);
        if (repeat_rejected<Member, Options>(seen))
            return input_error(parse_errc::repeated_argument, "Repeated argument", context,
                               option.argument_index);
        const auto value = attached ? *attached : cursor.take();
        return assign_text<Member, Options>(args, value, context, seen);
    } else {
        if (attached)
            return input_error(parse_errc::unexpected_value, "Unexpected value", context,
                               option.argument_index);
        if (repeat_rejected<Member, Options>(seen))
            return input_error(parse_errc::repeated_argument, "Repeated argument", context,
                               option.argument_index);
        using T = [:argument(Member, Options).arg_type:];
        if constexpr (Binding.action == argument::Action::Increment) {
            if (args.[:Member:] == std::numeric_limits<T>::max())
                return input_error(parse_errc::invalid_value, "Counter overflow", context,
                                   option.argument_index);
            ++args.[:Member:];
        } else {
            if constexpr (std::same_as<T, std::string>)
                args.[:Member:] = std::string{[:Binding.constant:].view()};
            else
                args.[:Member:] = static_cast<T>([:Binding.constant:]);
        }
        seen = true;
        return {};
    }
}

enum class builtin_request {
    none,
    help,
    version
};

inline bool matches_builtin(builtin_names names, bool is_short, std::string_view spelling) {
    for (std::size_t i = 0; i < names.size; ++i) {
        const auto &name = names.data[i];
        if (name.is_short == is_short &&
            (is_short ? spelling.size() == 1 && spelling.front() == name.short_name
                      : spelling == name.long_name.view()))
            return true;
    }
    return false;
}

template <settings Options, bool Root>
builtin_request find_builtin(bool is_short, std::string_view spelling) {
    if constexpr (Options.help)
        if (matches_builtin(Options.help_names, is_short, spelling))
            return builtin_request::help;
    if constexpr (Root && Options.version.configured)
        if (matches_builtin(Options.version_names, is_short, spelling))
            return builtin_request::version;
    return builtin_request::none;
}

template <typename Args, settings Options, static_text Path, bool Root>
scope_result terminal_request(builtin_request request, token_ref token, bool attached = false) {
    if (attached)
        return input_error(parse_errc::unexpected_value, "Unexpected value", token.text,
                           token.argument_index);
    if (request == builtin_request::help) {
        static constexpr auto text = make_help(^^Args, Options, Path, Root);
        return help_request{text.view()};
    }
    return version_request{std::string{Options.version.value.view()}};
}

template <typename Args, settings Options, static_text Path, bool Root, typename Source>
scope_result parse_long(Args &args, token_cursor<Source> &cursor, scope_state<Args, Options> &state,
                        token_ref token) {
    const auto equal = token.text.find('=');
    const auto name = token.text.substr(2, equal == std::string_view::npos ? equal : equal - 2);
    const auto attached =
        equal == std::string_view::npos
            ? std::optional<token_ref>{}
            : std::optional<token_ref>{{token.text.substr(equal + 1), token.argument_index}};
    if (const auto request = find_builtin<Options, Root>(false, name);
        request != builtin_request::none)
        return terminal_request<Args, Options, Path, Root>(request, token, attached.has_value());
    template for (constexpr auto field : scope_state<Args, Options>::fields) {
        constexpr auto index = field.index;
        template for (constexpr auto binding : parse_bindings(field.member, Options)) {
            if constexpr (!binding.is_short) {
                constexpr auto spelling = binding.name.view();
                if (name == spelling)
                    return apply_binding<field.member, binding, Options>(
                        args, cursor, token, attached, state.seen[index]);
            }
        }
    }
    return input_error(parse_errc::unknown_option, "Unknown option", token.text,
                       token.argument_index);
}

// A matched value-taking spelling consumes the rest of the group, including any '='.
template <typename Args, settings Options, static_text Path, bool Root, typename Source>
scope_result parse_short(Args &args, token_cursor<Source> &cursor,
                         scope_state<Args, Options> &state, token_ref token) {
    for (std::size_t offset = 1; offset < token.text.size(); ++offset) {
        if (const auto request = find_builtin<Options, Root>(true, token.text.substr(offset, 1));
            request != builtin_request::none)
            return terminal_request<Args, Options, Path, Root>(request, token);
        bool matched = false;
        template for (constexpr auto field : scope_state<Args, Options>::fields) {
            constexpr auto index = field.index;
            template for (constexpr auto binding : parse_bindings(field.member, Options)) {
                if constexpr (binding.is_short) {
                    constexpr auto letter = binding.name.view().front();
                    if (!matched && token.text[offset] == letter) {
                        matched = true;
                        if constexpr (binding.action == argument::Action::Value) {
                            const auto suffix = token.text.substr(offset + 1);
                            const auto attached =
                                suffix.empty()
                                    ? std::optional<token_ref>{}
                                    : std::optional<token_ref>{{suffix, token.argument_index}};
                            return apply_binding<field.member, binding, Options>(
                                args, cursor, token, attached, state.seen[index]);
                        } else {
                            auto result = apply_binding<field.member, binding, Options>(
                                args, cursor, token, std::nullopt, state.seen[index]);
                            if (!result || !std::holds_alternative<std::monostate>(*result))
                                return result;
                        }
                    }
                }
            }
        }
        if (!matched)
            return input_error(parse_errc::unknown_option, "Unknown option in", token.text,
                               token.argument_index);
    }
    return {};
}

template <typename Args, settings Options, static_text Path, bool Root, typename Source>
scope_result parse_scope(Args &args, token_cursor<Source> &cursor);

template <typename Variant>
inline constexpr auto alternative_indices = [] consteval {
    std::array<std::size_t, std::variant_size_v<Variant>> result{};
    for (std::size_t i = 0; i < result.size(); ++i)
        result[i] = i;
    return result;
}();

template <typename Child>
consteval auto command_aliases() {
    std::vector<static_text> result;
    for (const auto &name : read_named_metadata(^^Child, annotation_kind::command_name).names)
        result.emplace_back(name);
    return std::define_static_array(result);
}

// Recursion shares the cursor but never the parent's option namespace or occurrence state.
template <std::meta::info Member, settings Options, static_text Path, typename Args,
          typename Source>
scope_result select_command(Args &args, token_cursor<Source> &cursor, token_ref token, bool &seen) {
    using Variant = [:std::meta::type_of(Member):];
    if (!cursor.recognize)
        return input_error(parse_errc::unexpected_argument, "Command recognition disabled",
                           token.text, token.argument_index);
    template for (constexpr auto index : alternative_indices<Variant>) {
        using Child = std::variant_alternative_t<index, Variant>;
        if constexpr (!std::same_as<Child, std::monostate>) {
            static constexpr auto names = command_aliases<Child>();
            for (const auto &name : names) {
                if (token.text == name.view()) {
                    auto &storage = args.[:Member:];
                    if (storage.index() != index) {
                        storage.template emplace<index>();
                        reset_fields<Child, Options>(std::get<index>(storage));
                    }
                    seen = true;
                    return parse_scope<Child, Options, child_path(Path, ^^Child), false>(
                        std::get<index>(storage), cursor);
                }
            }
        }
    }
    return input_error(parse_errc::unknown_command, "Unknown command", token.text,
                       token.argument_index);
}

template <typename Args, settings Options, static_text Path, typename Source>
scope_result parse_positional(Args &args, token_cursor<Source> &cursor,
                              scope_state<Args, Options> &state, token_ref token) {
    template for (constexpr auto field : scope_state<Args, Options>::fields) {
        if constexpr (argument(field.member, Options).kind == argument::Kind::Positional) {
            constexpr auto index = field.index;
            constexpr auto position = field.position;
            if (state.position == position) {
                auto result = assign_text<field.member, Options>(
                    args, token, std::meta::identifier_of(field.member), state.seen[index]);
                if constexpr (argument(field.member, Options).shape != receiver_shape::collection)
                    if (result)
                        ++state.position;
                return result;
            }
        } else if constexpr (argument(field.member, Options).kind == argument::Kind::Selector) {
            constexpr auto position = field.position;
            constexpr auto index = field.index;
            if (state.position == position) {
                ++state.position;
                return select_command<field.member, Options, Path>(args, cursor, token,
                                                                   state.seen[index]);
            }
        }
    }
    return input_error(parse_errc::unexpected_argument, "Unexpected argument", token.text,
                       token.argument_index);
}

template <std::meta::info Member, settings Options>
consteval std::string_view missing_context() {
    std::string text{std::meta::identifier_of(Member)};
    const auto field = argument(Member, Options);
    if (!field.names.empty()) {
        const auto &name = field.names.front();
        text += std::string{" ("} + (name.is_short ? "-" : "--") + name.name + ")";
    }
    return static_text{text}.view();
}

template <typename Args, settings Options>
scope_result finish_scope(const scope_state<Args, Options> &state) {
    template for (constexpr auto field : scope_state<Args, Options>::fields) {
        if constexpr (argument(field.member, Options).requirement ==
                      argument::Requirement::Required) {
            constexpr auto index = field.index;
            if (!state.seen[index])
                return input_error(argument(field.member, Options).kind == argument::Kind::Selector
                                       ? parse_errc::missing_command
                                       : parse_errc::missing_required_argument,
                                   "Missing required argument",
                                   missing_context<field.member, Options>(), std::nullopt);
        }
    }
    return {};
}

template <typename Args, settings Options, static_text Path, bool Root, typename Source>
scope_result parse_scope(Args &args, token_cursor<Source> &cursor) {
    scope_state<Args, Options> state;
    while (!cursor.empty()) {
        // Raw activation precedes all recognition, including the first separator or help.
        template for (constexpr auto field : scope_state<Args, Options>::fields) {
            if constexpr (argument(field.member, Options).kind == argument::Kind::Remainder) {
                constexpr auto position = field.position;
                if (state.position == position) {
                    while (!cursor.empty())
                        args.[:field.member:].emplace_back(cursor.take().text);
                    return finish_scope(state);
                }
            }
        }
        const auto token = cursor.take();
        if (cursor.recognize && token.text == "--") {
            cursor.recognize = false;
            continue;
        }
        auto result = [&]() -> scope_result {
            if (cursor.recognize) {
                if (token.text.starts_with("--"))
                    return parse_long<Args, Options, Path, Root>(args, cursor, state, token);
                if (token.text.size() > 1 && token.text.front() == '-' &&
                    !negative_number(token.text))
                    return parse_short<Args, Options, Path, Root>(args, cursor, state, token);
            }
            return parse_positional<Args, Options, Path>(args, cursor, state, token);
        }();
        if (!result || !std::holds_alternative<std::monostate>(*result))
            return result;
    }
    return finish_scope(state);
}

template <typename Args, settings Options, typename Source>
parse_result<Args> parse_input(token_cursor<Source> cursor) {
    static_assert(valid_schema<Args, Options>);
    Args args{};
    reset_fields<Args, Options>(args);
    auto result = parse_scope<Args, Options, canonical_name(^^Args), true>(args, cursor);
    if (!result)
        return std::unexpected(std::move(result.error()));
    if (auto *help = std::get_if<help_request>(&*result))
        return parse_result<Args>{std::in_place, std::in_place_index<1>, *help};
    if (auto *version = std::get_if<version_request>(&*result))
        return parse_result<Args>{std::in_place, std::in_place_index<2>, std::move(*version)};
    return parse_result<Args>{std::in_place, std::in_place_index<0>, std::move(args)};
}

} // namespace detail

// argv[0] is the executable token; input strings are borrowed only for this call.
template <typename Args, settings Settings = settings{}>
parse_result<Args> parse(int argc, const char *const *argv) {
    return detail::parse_input<Args, Settings>(
        detail::token_cursor{detail::argv_source{argc, argv}, std::size_t{1}});
}

// The span contains argument tokens only, including their explicit byte lengths.
template <typename Args, settings Settings = settings{}>
parse_result<Args> parse(std::span<const std::string_view> arguments) {
    return detail::parse_input<Args, Settings>(
        detail::token_cursor{detail::span_source{arguments}, std::size_t{0}});
}

} // namespace clap

#endif
