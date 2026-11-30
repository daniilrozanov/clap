#ifndef CLAP_PARSE_H
#define CLAP_PARSE_H

#include <clap/annotations.h>
#include <clap/argument.h>
#include <clap/detail/conversion.h>
#include <clap/detail/input.h>
#include <clap/detail/schema.h>
#include <clap/settings.h>

#include <array>
#include <concepts>
#include <cstddef>
#include <expected>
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
    if constexpr (argument(Member, Options).shape != receiver_shape::collection) {
        auto converted = convert_value<T>(value.text);
        if (!converted)
            return input_error(parse_errc::invalid_value, "Invalid value", context,
                               value.argument_index);
        args.[:Member:] = std::move(*converted);
        seen = true;
        return {};
    } else {
        // Collection storage actions are introduced in stage 09.
        return input_error(parse_errc::invalid_value, "Collection parsing not implemented", context,
                           value.argument_index);
    }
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
        const auto value = attached ? *attached : cursor.take();
        return assign_text<Member, Options>(args, value, context, seen);
    } else {
        if (attached)
            return input_error(parse_errc::unexpected_value, "Unexpected value", context,
                               option.argument_index);
        if constexpr (argument(Member, Options).arg_type == ^^bool) {
            args.[:Member:] = [:Binding.constant:];
            seen = true;
            return {};
        } else {
            // Non-Boolean constants and counter updates are introduced in stages 11–12.
            return input_error(parse_errc::invalid_value, "Action not implemented", context,
                               option.argument_index);
        }
    }
}

template <typename Args, settings Options, typename Source>
scope_result parse_long(Args &args, token_cursor<Source> &cursor, scope_state<Args, Options> &state,
                        token_ref token) {
    const auto equal = token.text.find('=');
    const auto name = token.text.substr(2, equal == std::string_view::npos ? equal : equal - 2);
    const auto attached =
        equal == std::string_view::npos
            ? std::optional<token_ref>{}
            : std::optional<token_ref>{{token.text.substr(equal + 1), token.argument_index}};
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
template <typename Args, settings Options, typename Source>
scope_result parse_short(Args &args, token_cursor<Source> &cursor,
                         scope_state<Args, Options> &state, token_ref token) {
    for (std::size_t offset = 1; offset < token.text.size(); ++offset) {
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

template <typename Args, settings Options>
scope_result parse_positional(Args &args, scope_state<Args, Options> &state, token_ref token) {
    template for (constexpr auto field : scope_state<Args, Options>::fields) {
        if constexpr (argument(field.member, Options).kind == argument::Kind::Positional) {
            constexpr auto index = field.index;
            constexpr auto position = field.position;
            if (state.position == position) {
                auto result = assign_text<field.member, Options>(
                    args, token, std::meta::identifier_of(field.member), state.seen[index]);
                if (result)
                    ++state.position;
                return result;
            }
        }
    }
    return input_error(parse_errc::unexpected_argument, "Unexpected argument", token.text,
                       token.argument_index);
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
                                   std::meta::identifier_of(field.member), std::nullopt);
        }
    }
    return {};
}

template <typename Args, settings Options, typename Source>
scope_result parse_scope(Args &args, token_cursor<Source> &cursor) {
    scope_state<Args, Options> state;
    while (!cursor.empty()) {
        const auto token = cursor.take();
        auto result = [&]() -> scope_result {
            if (token.text.starts_with("--"))
                return parse_long<Args, Options>(args, cursor, state, token);
            if (token.text.size() > 1 && token.text.front() == '-' && !negative_number(token.text))
                return parse_short<Args, Options>(args, cursor, state, token);
            return parse_positional<Args, Options>(args, state, token);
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
    auto result = parse_scope<Args, Options>(args, cursor);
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
