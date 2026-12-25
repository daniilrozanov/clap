#ifndef CLAP_DETAIL_PARSE_H
#define CLAP_DETAIL_PARSE_H

#include <clap/annotations.h>
#include <clap/detail/annotations.h>
#include <clap/detail/argument.h>
#include <clap/detail/conversion.h>
#include <clap/detail/input.h>
#include <clap/detail/nothrow.h>
#include <clap/detail/schema.h>
#include <clap/detail/utils.h>
#include <clap/parse_error.h>
#include <clap/scanner.h>
#include <clap/settings.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <expected>
#include <limits>
#include <optional>
#include <string_view>
#include <utility>
#include <variant>

namespace clap {

/**
 * Report a terminal help request for the active command or a named descendant.
 *
 * This is a successful control outcome of @ref clap::parse.
 * It does not contain partially populated arguments.
 */
struct help_request {
    /// Generated help text with static lifetime.
    std::string_view text;
};

/**
 * Hold parsed arguments, a help request, or an input error.
 *
 * The type depends on the argument structure and parser settings, but not the
 * help formatter. An error contains no partial `Args`.
 */
template <typename Args, settings Settings = settings{}>
using parse_result = std::expected<std::variant<Args, help_request>, parse_error<Args, Settings>>;

namespace detail {

using scope_result = std::expected<std::optional<help_request>, failure>;

inline scope_result child_result(scope_result result, std::size_t offset) noexcept {
    if (!result)
        result.error().site += offset;
    return result;
}

/// Retain only the last K whole candidates since the last delimiter-bearing vector token.
template <std::size_t K>
class positional_buffer {
public:
    bool empty() const { return count == 0; }

    token_ref pop() {
        const auto token = tokens[first];
        first = (first + 1) % K;
        --count;
        return token;
    }

    scope_result route(token_ref token, std::string_view delimiter, auto commit) {
        const bool forced = !delimiter.empty() && token.text.contains(delimiter);
        while (count == K || (forced && !empty()))
            if (auto result = commit(pop()); !result)
                return result;
        if (forced)
            return commit(token);
        tokens[(first + count) % K] = token;
        ++count;
        return {};
    }

private:
    std::array<token_ref, K> tokens;

    std::size_t first = 0;

    std::size_t count = 0;
};

template <>
struct positional_buffer<0> {};

template <schema Schema>
struct scope_state {
    std::array<bool, Schema.fields().size()> seen{};
    std::size_t position = 0;
    [[no_unique_address]] positional_buffer<Schema.suffix_size()> pending;
};

// Reset counters and raw tails after aggregate initialization, including active command storage.
template <schema Schema, typename Args>
void reset_fields(Args &args) {
    template for (constexpr auto index : Schema.indices()) {
        constexpr auto field = Schema.fields()[index];
        if constexpr (field.kind == field_kind::counter) {
            field_access<field>(args) = 0;
        } else if constexpr (field.kind == field_kind::remainder) {
            field_access<field>(args).clear();
        } else if constexpr (field.kind == field_kind::selector) {
            auto &storage = field_access<field>(args);
            template for (constexpr auto command : Schema.commands()) {
                constexpr auto index = command.alternative;
                if (storage.index() == index)
                    reset_fields<*command.child>(std::get<index>(storage));
            }
        }
    }
}

// Each specialization converts to the member's exact value type and splices direct access.
template <field_record Field, typename Args>
scope_result
assign_text(Args &args, input_location value, std::size_t site, bool &seen,
            input_context context = input_context::ordinary) noexcept(nothrow_text_assignment<Args, Field>) {
    using T = field_value<Args, Field>;
    auto &receiver = field_access<Field>(args);
    const auto delimiter = Field.active_delimiter(context);
    auto remaining = value.fragment();
    while (true) {
        const auto end = delimiter.empty() ? std::string_view::npos : remaining.find(delimiter);
        const auto piece = remaining.substr(0, end);
        auto converted = scanner<T>::scan(std::string_view{piece});
        if (!converted) {
            const token_ref token{.text = value.token, .argument_index = value.argument_index};
            const auto location = token.location(piece);
            return std::unexpected(failure{.code = parse_errc::invalid_value,
                                           .context = context,
                                           .attached = value.offset != 0 && location.offset == value.offset,
                                           .site = site,
                                           .location = location,
                                           .cause = converted.error()});
        }
        if constexpr (Field.shape == receiver_shape::collection) {
            if constexpr (Field.kind != field_kind::remainder)
                if (!seen)
                    receiver.clear();
            receiver.push_back(std::move(*converted));
        } else {
            receiver = std::move(*converted);
        }
        seen = true;
        if (end == std::string_view::npos)
            return {};
        remaining.remove_prefix(end + delimiter.size());
    }
}

// Consumption belongs to a spelling, not a field. Zero-value names keep scanning short groups.
template <field_record Field, binding_record Binding, typename Args>
scope_result apply_binding(Args &args, token_cursor &cursor, input_location option,
                           std::optional<input_location> attached, std::size_t site,
                           bool &seen) noexcept(nothrow_binding<Args, Field, Binding>) {
    if (Binding.takes_value() && !attached && cursor.empty())
        return std::unexpected(failure{.code = parse_errc::missing_value, .site = site, .location = option});
    if (!Binding.takes_value() && attached)
        return std::unexpected(failure{.code = parse_errc::unexpected_value, .site = site, .location = *attached});
    if (Field.on_repeat == repeat_policy::error && seen)
        return std::unexpected(failure{.code = parse_errc::repeated_argument, .site = site, .location = option});

    if constexpr (Binding.takes_value()) {
        const auto value = attached ? *attached : cursor.take().location();
        return assign_text<Field>(args, value, site, seen);
    } else {
        using T = field_value<Args, Field>;
        auto &receiver = field_access<Field>(args);
        if constexpr (Binding.action == binding_action::increment) {
            if (receiver == std::numeric_limits<T>::max())
                return std::unexpected(failure{.code = parse_errc::invalid_value, .site = site, .location = option});
            ++receiver;
        } else {
            constexpr auto constant = binding_constant(field_member<Args, Field>(), Binding);
            receiver = constant_value<T>([:constant:]);
        }
        seen = true;
        return {};
    }
}

template <schema Schema, auto Help>
inline constexpr help_request generated_help{static_text{Help(Schema, Schema.path.view())}.view()};

template <schema Schema, auto Help, typename Args>
scope_result parse_long(Args &args, token_cursor &cursor, scope_state<Schema> &state, token_ref token) {
    const auto equal = token.text.find('=');
    const auto spelling = token.text.substr(0, equal);
    const auto name = spelling.substr(2);
    std::optional<input_location> attached;
    if (equal != std::string_view::npos)
        attached = token.location(token.text.substr(equal + 1));
    template for (constexpr const auto &binding : Schema.help_bindings()) {
        if (!binding.is_short && name == binding.name.view()) {
            if (attached)
                return std::unexpected(failure{.code = parse_errc::unexpected_value,
                                               .site = binding_site(Schema, binding),
                                               .location = *attached});
            return generated_help<Schema, Help>;
        }
    }
    template for (constexpr auto index : Schema.indices()) {
        constexpr const auto &field = Schema.fields()[index];
        template for (constexpr const auto &binding : Schema.bindings(field)) {
            if constexpr (!binding.is_short) {
                if (name == binding.name.view())
                    return apply_binding<field, binding>(args, cursor, token.location(spelling), attached,
                                                         binding_site(Schema, binding), state.seen[index]);
            }
        }
    }
    return std::unexpected(failure{.code = parse_errc::unknown_option, .location = token.location(spelling)});
}

// A matched value-taking spelling consumes the rest of the group, including any '='.
template <schema Schema, typename Args>
scope_result consume_short(Args &args, token_cursor &cursor, scope_state<Schema> &state, token_ref token,
                           std::string_view &group) {
    const auto member = token.location(group.substr(0, 1));
    template for (constexpr auto index : Schema.indices()) {
        constexpr const auto &field = Schema.fields()[index];
        template for (constexpr const auto &binding : Schema.bindings(field)) {
            if (binding.is_short && group.front() == binding.name.view().front()) {
                group.remove_prefix(1);
                std::optional<input_location> attached;
                if (binding.takes_value() && !group.empty())
                    attached = token.location(std::exchange(group, {}));
                return apply_binding<field, binding>(args, cursor, member, attached, binding_site(Schema, binding),
                                                     state.seen[index]);
            }
        }
    }
    return std::unexpected(failure{.code = parse_errc::unknown_option, .location = member});
}

template <schema Schema, auto Help, typename Args>
scope_result parse_short(Args &args, token_cursor &cursor, scope_state<Schema> &state, token_ref token) {
    auto group = token.text.substr(1);
    while (!group.empty()) {
        template for (constexpr auto binding : Schema.help_bindings()) {
            if (binding.is_short && group.front() == binding.name.view().front())
                return generated_help<Schema, Help>;
        }
        if (auto result = consume_short(args, cursor, state, token, group); !result)
            return result;
    }
    return {};
}

template <schema Schema, auto Help>
scope_result parse_help_command(token_cursor &cursor) {
    if (cursor.empty())
        return generated_help<Schema, Help>;
    const auto target = cursor.take();
    template for (constexpr auto command : Schema.commands()) {
        if (has_alias(command.child->names(), target.text))
            return child_result(parse_help_command<*command.child, Help>(cursor),
                                site_count(Schema, command.alternative));
    }
    if constexpr (Schema.commands().empty())
        return std::unexpected(failure{.code = parse_errc::unexpected_argument,
                                       .context = input_context::help_target,
                                       .location = target.location()});
    else {
        constexpr auto selector = std::ranges::find(Schema.fields(), field_kind::selector, &field_record::kind);
        return std::unexpected(failure{.code = parse_errc::unknown_command,
                                       .context = input_context::help_target,
                                       .site = field_site(selector - Schema.fields().begin()),
                                       .location = target.location()});
    }
}

template <schema Schema, auto Help, typename Args>
scope_result parse_scope(Args &args, token_cursor &cursor);

// Recursion shares the cursor but never the parent's option namespace or occurrence state.
template <schema Schema, std::size_t Index, auto Help, typename Args>
scope_result select_command(Args &args, token_cursor &cursor, token_ref token, bool &seen) {
    if (cursor.separator)
        return std::unexpected(failure{.code = parse_errc::command_recognition_disabled,
                                       .context = input_context::after_separator,
                                       .site = field_site(Index),
                                       .location = token.location()});
    if constexpr (Schema.help_command())
        if (token.text == "help")
            return parse_help_command<Schema, Help>(cursor);
    template for (constexpr auto command : Schema.commands()) {
        if (has_alias(command.child->names(), token.text)) {
            constexpr auto index = command.alternative;
            auto &storage = field_access<Schema.fields()[Index]>(args);
            if (storage.index() != index) {
                storage.template emplace<index>();
                reset_fields<*command.child>(std::get<index>(storage));
            }
            seen = true;
            return child_result(parse_scope<*command.child, Help>(std::get<index>(storage), cursor),
                                site_count(Schema, index));
        }
    }
    return std::unexpected(
        failure{.code = parse_errc::unknown_command, .site = field_site(Index), .location = token.location()});
}

template <field_record Field, typename Args>
std::size_t supplied_items(const Args &args, bool seen) noexcept {
    return seen ? field_access<Field>(args).size() : 0;
}

template <schema Schema, auto Help, typename Args>
scope_result parse_positional(Args &args, token_cursor &cursor, scope_state<Schema> &state, token_ref token) {
    template for (constexpr auto index : Schema.indices()) {
        constexpr const auto &field = Schema.fields()[index];
        if constexpr (field.kind == field_kind::positional) {
            constexpr auto position = Schema.position(index);
            if (state.position == position) {
                auto &seen = state.seen[index];
                auto assign = [&](token_ref value) {
                    return assign_text<field>(args, value.location(), field_site(index), seen,
                                              cursor.context(value.argument_index));
                };
                if constexpr (field.multiple() && Schema.suffix_size() != 0) {
                    if (supplied_items<field>(args, seen) >= field.min_items)
                        return state.pending.route(token, field.active_delimiter(cursor.context(token.argument_index)),
                                                   assign);
                }
                if constexpr (!field.multiple())
                    ++state.position;
                return assign(token);
            }
        } else if constexpr (field.kind == field_kind::selector) {
            constexpr auto position = Schema.position(index);
            if (state.position == position) {
                ++state.position;
                return select_command<Schema, index, Help>(args, cursor, token, state.seen[index]);
            }
        }
    }
    return std::unexpected(failure{.code = parse_errc::unexpected_argument,
                                   .context = cursor.context(token.argument_index),
                                   .location = token.location()});
}

template <schema Schema, typename Args>
scope_result finish_scope(const Args &args, const scope_state<Schema> &state, input_context context) {
    template for (constexpr auto index : Schema.indices()) {
        constexpr const auto &field = Schema.fields()[index];
        if constexpr (field.required) {
            constexpr auto code = field.kind == field_kind::selector ? parse_errc::missing_command
                                                                     : parse_errc::missing_required_argument;
            if (!state.seen[index])
                return std::unexpected(failure{.code = code,
                                               .context = field.named() ? input_context::ordinary : context,
                                               .site = field_site(index)});
        } else if constexpr (field.min_items != 0) {
            if (const auto supplied = supplied_items<field>(args, state.seen[index]); supplied < field.min_items)
                return std::unexpected(failure{.code = parse_errc::too_few_values,
                                               .context = context,
                                               .site = field_site(index),
                                               .supplied = supplied});
        }
    }
    return {};
}

template <schema Schema, auto Help, typename Args>
scope_result parse_scope(Args &args, token_cursor &cursor) {
    scope_state<Schema> state;
    while (!cursor.empty()) {
        // Raw activation precedes all recognition, including the first separator or help.
        template for (constexpr auto index : Schema.indices()) {
            constexpr const auto &field = Schema.fields()[index];
            if constexpr (field.kind == field_kind::remainder) {
                constexpr auto position = Schema.position(index);
                if (state.position == position) {
                    const auto context = cursor.context(cursor.position);
                    while (!cursor.empty())
                        if (auto result = assign_text<field>(args, cursor.take().location(), field_site(index),
                                                             state.seen[index], context);
                            !result)
                            return result;
                    return finish_scope(args, state, context);
                }
            }
        }
        const auto token = cursor.take();
        if (!cursor.separator && token.text == "--") {
            cursor.separator = token.argument_index;
            continue;
        }
        auto result = [&]() -> scope_result {
            if (!cursor.separator) {
                if (token.text.starts_with("--"))
                    return parse_long<Schema, Help>(args, cursor, state, token);
                if (token.text.size() > 1 && token.text.front() == '-')
                    return parse_short<Schema, Help>(args, cursor, state, token);
            }
            return parse_positional<Schema, Help>(args, cursor, state, token);
        }();
        if (!result || *result)
            return result;
    }
    if constexpr (Schema.suffix_size() != 0) {
        if (!state.pending.empty()) {
            ++state.position; // Leave the vector and use ordinary scalar dispatch for the suffix.
            do {
                if (auto result = parse_positional<Schema, Help>(args, cursor, state, state.pending.pop()); !result)
                    return result;
            } while (!state.pending.empty());
        }
    }
    return finish_scope(args, state, cursor.context(cursor.position));
}

template <typename Args, settings Options, auto Help>
auto parse_input(token_cursor cursor) noexcept(nothrow_parse_input<Args, Options>()) {
    Args args{};
    reset_fields<command_schema<Args, Options>>(args);
    auto result = parse_scope<command_schema<Args, Options>, Help>(args, cursor);
    if (!result)
        return parse_result<Args, Options>{std::unexpect, parse_error<Args, Options>{result.error()}};
    if (*result)
        return parse_result<Args, Options>{std::in_place, std::in_place_index<1>, **result};
    return parse_result<Args, Options>{std::in_place, std::in_place_index<0>, std::move(args)};
}

} // namespace detail

} // namespace clap

#endif
