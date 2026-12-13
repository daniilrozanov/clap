#ifndef CLAP_DETAIL_PARSE_H
#define CLAP_DETAIL_PARSE_H

#include <clap/annotations.h>
#include <clap/detail/argument.h>
#include <clap/detail/conversion.h>
#include <clap/detail/help.h>
#include <clap/detail/input.h>
#include <clap/detail/nothrow.h>
#include <clap/detail/schema.h>
#include <clap/detail/utils.h>
#include <clap/scan_error.h>
#include <clap/settings.h>

#include <array>
#include <concepts>
#include <cstddef>
#include <expected>
#include <limits>
#include <meta>
#include <optional>
#include <ranges>
#include <string>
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

/** Report a successful terminal request for the configured root version text. */
struct version_request {
    /// Application-supplied version text with static lifetime.
    std::string_view text;
};

/** Classify the first command-line input error reported by @ref clap::parse. */
enum class parse_errc {
    /// A long option, short option, or short-group member is not recognized.
    unknown_option,
    /// A value-taking option has neither an attached value nor a following token.
    missing_value,
    /// A zero-value option or built-in request received an attached long-option value.
    unexpected_value,
    /// Textual conversion failed or a counter overflowed.
    invalid_value,
    /// A named single value or flag occurred again under the rejecting repetition policy.
    repeated_argument,
    /// A token has no positional receiver, or command selection was attempted after `--`.
    unexpected_argument,
    /// A token at the command selector does not match a command alias.
    unknown_command,
    /// Normal completion found a missing required field or an unmet positional vector minimum.
    missing_required_argument,
    /// Normal completion found a required selector with no command selected.
    missing_command,
};

/**
 * Describe a command-line input failure without allocating diagnostic text.
 *
 * Construction and copying of this metadata do not allocate or throw.
 * Formatting is deferred to @ref clap::parse_error::to_string.
 *
 * @par Lifetime
 * - Schema context and built-in reason text have static lifetime.
 * - Token context borrows input bytes.
 *   Those bytes must remain valid and unchanged while the context is used.
 *   The input pointer array need not remain alive.
 * - A scanner's explicit message follows @ref clap::scan_error lifetime requirements.
 *   Both `cause` and `reason` may refer to that storage.
 */
struct parse_error {
    /// Failure category.
    parse_errc code;

    /**
     * Index of the responsible token in the original `argv` array.
     *
     * A separate value uses its own index.
     * An attached value or missing option value uses the option's index.
     * Missing requirements use `std::nullopt`.
     */
    std::optional<std::size_t> argument_index;

    /**
     * Human-readable reason without the context suffix.
     *
     * Scan failures refer to `cause->msg()`.
     * Other input errors use static text.
     */
    std::string_view reason;

    /// Static schema text or borrowed input bytes identifying the error context.
    std::string_view context;

    /**
     * Original scanner failure, when textual conversion failed.
     *
     * Present only with @ref clap::parse_errc::invalid_value.
     * Counter overflow and all non-scan errors leave this empty.
     */
    std::optional<scan_error> cause{};

    /**
     * Format an owned diagnostic string.
     *
     * Preserves all reason and context bytes, including embedded nulls.
     * Allocation failures propagate as ordinary C++ exceptions.
     *
     * @returns `reason + ": " + context`.
     */
    std::string to_string() const { return std::string(reason) + ": " + std::string(context); }
};

/**
 * Hold parsed arguments, a successful terminal request, or an input error.
 *
 * The type does not depend on which built-in requests are enabled.
 * An error contains no partial `Args`.
 *
 * @tparam Args Root command's argument structure.
 */
template <typename Args>
using parse_result = std::expected<std::variant<Args, help_request, version_request>, parse_error>;

namespace detail {

// Internal completion is separate from the Args storage, ready for terminal scope outcomes.
using scope_result = std::expected<std::variant<std::monostate, help_request, version_request>, parse_error>;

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

inline std::unexpected<parse_error> input_error(parse_errc code, std::string_view reason, std::string_view context,
                                                std::optional<std::size_t> index) noexcept {
    return std::unexpected(parse_error{.code = code, .argument_index = index, .reason = reason, .context = context});
}

// Reset counters and raw tails after aggregate initialization, including active command storage.
template <schema Schema, typename Args>
void reset_fields(Args &args) {
    template for (constexpr auto index : Schema.indices()) {
        constexpr auto field = Schema.fields()[index];
        constexpr auto member = field_member<Args, index>();
        if constexpr (field.kind == field_kind::counter) {
            args.[:member:] = 0;
        } else if constexpr (field.kind == field_kind::remainder) {
            args.[:member:].clear();
        } else if constexpr (field.kind == field_kind::selector) {
            auto &storage = args.[:member:];
            template for (constexpr auto command : Schema.commands()) {
                constexpr auto index = command.alternative;
                if (storage.index() == index)
                    reset_fields<*command.child>(std::get<index>(storage));
            }
        }
    }
}

// Each specialization converts to the member's exact value type and splices direct access.
template <field_record Field, std::size_t Index, typename Args>
scope_result assign_text(Args &args, token_ref value, std::string_view context,
                         bool &seen) noexcept(nothrow_text_assignment<Args, Index>) {
    constexpr auto member = field_member<Args, Index>();
    using T = field_value<Args, Index>;
    constexpr auto delimiter = Field.delimiter.view();
    while (true) {
        auto end = std::string_view::npos;
        if constexpr (!delimiter.empty())
            end = value.text.find(delimiter);
        auto converted = scanner<T>::scan(value.text.substr(0, end));
        if (!converted)
            return std::unexpected(parse_error{.code = parse_errc::invalid_value,
                                               .argument_index = value.argument_index,
                                               .reason = converted.error().msg(),
                                               .context = context,
                                               .cause = converted.error()});
        if constexpr (Field.shape == receiver_shape::collection) {
            if constexpr (Field.kind != field_kind::remainder)
                if (!seen)
                    args.[:member:].clear();
            args.[:member:].push_back(std::move(*converted));
        } else {
            args.[:member:] = std::move(*converted);
        }
        seen = true;
        if (end == std::string_view::npos)
            return {};
        value.text.remove_prefix(end + delimiter.size());
    }
}

template <field_record Field>
bool repeat_rejected(bool seen) {
    if constexpr (Field.on_repeat == repeat_policy::error)
        return seen;
    return false;
}

// Consumption belongs to a spelling, not a field. Zero-value names keep scanning short groups.
template <field_record Field, std::size_t Index, binding_record Binding, typename Args>
scope_result apply_binding(Args &args, token_cursor &cursor, token_ref option, std::optional<token_ref> attached,
                           bool &seen) noexcept(nothrow_binding<Args, Index, Binding>) {
    constexpr auto member = field_member<Args, Index>();
    constexpr auto context = Binding.name.view();
    if constexpr (Binding.action == binding_action::value) {
        if (!attached && cursor.empty())
            return input_error(parse_errc::missing_value, "Missing value", context, option.argument_index);
        if (repeat_rejected<Field>(seen))
            return input_error(parse_errc::repeated_argument, "Repeated argument", context, option.argument_index);
        const auto value = attached ? *attached : cursor.take();
        return assign_text<Field, Index>(args, value, context, seen);
    } else {
        if (attached)
            return input_error(parse_errc::unexpected_value, "Unexpected value", context, option.argument_index);
        if (repeat_rejected<Field>(seen))
            return input_error(parse_errc::repeated_argument, "Repeated argument", context, option.argument_index);
        using T = field_value<Args, Index>;
        if constexpr (Binding.action == binding_action::increment) {
            if (args.[:member:] == std::numeric_limits<T>::max())
                return input_error(parse_errc::invalid_value, "Counter overflow", context, option.argument_index);
            ++args.[:member:];
        } else {
            constexpr auto constant = binding_constant(member, Binding);
            if constexpr (std::same_as<T, std::string>)
                args.[:member:] = T{[:constant:].view()};
            else
                args.[:member:] = static_cast<T>([:constant:]);
        }
        seen = true;
        return {};
    }
}

template <schema Schema>
binding_action find_builtin(bool is_short, std::string_view spelling) {
    template for (constexpr auto binding : Schema.builtin_bindings()) {
        constexpr auto short_name = binding.is_short;
        constexpr auto name = binding.name.view();
        constexpr auto action = binding.action;
        if (is_short == short_name && spelling == name)
            return action;
    }
    return binding_action::none;
}

template <schema Schema, static_text Path, auto Help>
scope_result terminal_request(binding_action request, token_ref token, bool attached = false) {
    if (attached)
        return input_error(parse_errc::unexpected_value, "Unexpected value", token.text, token.argument_index);
    if (request == binding_action::help) {
        static constexpr auto text = static_text{Help(Schema, Path.view())};
        return help_request{text.view()};
    }
    constexpr auto version = Schema.version_text().view();
    return version_request{version};
}

template <schema Schema, static_text Path, auto Help, typename Args>
scope_result parse_long(Args &args, token_cursor &cursor, scope_state<Schema> &state, token_ref token) {
    const auto equal = token.text.find('=');
    const auto name = token.text.substr(2, equal == std::string_view::npos ? equal : equal - 2);
    const auto attached = equal == std::string_view::npos
                              ? std::optional<token_ref>{}
                              : std::optional<token_ref>{{token.text.substr(equal + 1), token.argument_index}};
    if constexpr (!Schema.builtin_bindings().empty())
        if (const auto request = find_builtin<Schema>(false, name); request != binding_action::none)
            return terminal_request<Schema, Path, Help>(request, token, attached.has_value());
    template for (constexpr auto index : Schema.indices()) {
        constexpr auto field = Schema.fields()[index];
        template for (constexpr auto binding : Schema.bindings(field)) {
            if constexpr (!binding.is_short) {
                constexpr auto spelling = binding.name.view();
                if (name == spelling)
                    return apply_binding<field, index, binding>(args, cursor, token, attached, state.seen[index]);
            }
        }
    }
    return input_error(parse_errc::unknown_option, "Unknown option", token.text, token.argument_index);
}

// A matched value-taking spelling consumes the rest of the group, including any '='.
template <schema Schema, static_text Path, auto Help, typename Args>
scope_result parse_short(Args &args, token_cursor &cursor, scope_state<Schema> &state, token_ref token) {
    for (const auto offset : std::views::indices(token.text.size()) | std::views::drop(1)) {
        if constexpr (!Schema.builtin_bindings().empty())
            if (const auto request = find_builtin<Schema>(true, token.text.substr(offset, 1));
                request != binding_action::none)
                return terminal_request<Schema, Path, Help>(request, token);
        bool matched = false;
        template for (constexpr auto index : Schema.indices()) {
            constexpr auto field = Schema.fields()[index];
            template for (constexpr auto binding : Schema.bindings(field)) {
                if constexpr (binding.is_short) {
                    constexpr auto letter = binding.name.view().front();
                    if (!matched && token.text[offset] == letter) {
                        matched = true;
                        if constexpr (binding.action == binding_action::value) {
                            const auto suffix = token.text.substr(offset + 1);
                            const auto attached = suffix.empty()
                                                      ? std::optional<token_ref>{}
                                                      : std::optional<token_ref>{{suffix, token.argument_index}};
                            return apply_binding<field, index, binding>(args, cursor, token, attached,
                                                                        state.seen[index]);
                        } else {
                            auto result = apply_binding<field, index, binding>(args, cursor, token, std::nullopt,
                                                                               state.seen[index]);
                            if (!result || !std::holds_alternative<std::monostate>(*result))
                                return result;
                        }
                    }
                }
            }
        }
        if (!matched)
            return input_error(parse_errc::unknown_option, "Unknown option in", token.text, token.argument_index);
    }
    return {};
}

template <schema Schema, static_text Path, auto Help>
scope_result parse_help_command(token_cursor &cursor, token_ref token) {
    if (cursor.empty())
        return terminal_request<Schema, Path, Help>(binding_action::help, token);
    const auto target = cursor.take();
    template for (constexpr auto command : Schema.commands()) {
        static constexpr auto names = command.child->names();
        for (const auto &name : names) {
            if (target.text == name.view())
                return parse_help_command<*command.child, child_path(Path, *command.child), Help>(cursor, target);
        }
    }
    if constexpr (Schema.commands().empty())
        return input_error(parse_errc::unexpected_argument, "Unexpected argument", target.text, target.argument_index);
    else
        return input_error(parse_errc::unknown_command, "Unknown command", target.text, target.argument_index);
}

template <schema Schema, static_text Path, auto Help, typename Args>
scope_result parse_scope(Args &args, token_cursor &cursor);

// Recursion shares the cursor but never the parent's option namespace or occurrence state.
template <schema Schema, std::size_t Index, static_text Path, auto Help, typename Args>
scope_result select_command(Args &args, token_cursor &cursor, token_ref token, bool &seen) {
    if (!cursor.recognize)
        return input_error(parse_errc::unexpected_argument, "Command recognition disabled", token.text,
                           token.argument_index);
    if constexpr (Schema.help_command())
        if (token.text == "help")
            return parse_help_command<Schema, Path, Help>(cursor, token);
    template for (constexpr auto command : Schema.commands()) {
        constexpr auto index = command.alternative;
        static constexpr auto names = command.child->names();
        for (const auto &name : names) {
            if (token.text == name.view()) {
                constexpr auto member = field_member<Args, Index>();
                auto &storage = args.[:member:];
                if (storage.index() != index) {
                    storage.template emplace<index>();
                    reset_fields<*command.child>(std::get<index>(storage));
                }
                seen = true;
                return parse_scope<*command.child, child_path(Path, *command.child), Help>(std::get<index>(storage),
                                                                                           cursor);
            }
        }
    }
    return input_error(parse_errc::unknown_command, "Unknown command", token.text, token.argument_index);
}

template <schema Schema, static_text Path, auto Help, typename Args>
scope_result parse_positional(Args &args, token_cursor &cursor, scope_state<Schema> &state, token_ref token) {
    template for (constexpr auto index : Schema.indices()) {
        constexpr auto field = Schema.fields()[index];
        if constexpr (field.kind == field_kind::positional) {
            constexpr auto position = Schema.position(index);
            if (state.position == position) {
                constexpr auto context = field.identifier.view();
                if constexpr (field.multiple() && Schema.suffix_size() != 0) {
                    if constexpr (field.min_items != 0) {
                        constexpr auto member = field_member<Args, index>();
                        if (!state.seen[index] || args.[:member:].size() < field.min_items)
                            return assign_text<field, index>(args, token, context, state.seen[index]);
                    }
                    constexpr auto delimiter = field.delimiter.view();
                    return state.pending.route(token, delimiter, [&](token_ref value) {
                        return assign_text<field, index>(args, value, context, state.seen[index]);
                    });
                } else {
                    if constexpr (!field.multiple())
                        ++state.position;
                    return assign_text<field, index>(args, token, context, state.seen[index]);
                }
            }
        } else if constexpr (field.kind == field_kind::selector) {
            constexpr auto position = Schema.position(index);
            if (state.position == position) {
                ++state.position;
                return select_command<Schema, index, Path, Help>(args, cursor, token, state.seen[index]);
            }
        }
    }
    return input_error(parse_errc::unexpected_argument, "Unexpected argument", token.text, token.argument_index);
}

consteval std::string_view missing_context(const schema &command, const field_record &field) {
    std::string text{field.identifier.view()};
    if (const auto bindings = command.bindings(field); !bindings.empty()) {
        const auto &binding = bindings.front();
        text += std::string{" ("} + (binding.is_short ? "-" : "--") + std::string(binding.name.view()) + ")";
    }
    return static_text{text}.view();
}

template <schema Schema, typename Args>
scope_result finish_scope(const Args &args, const scope_state<Schema> &state) {
    template for (constexpr auto index : Schema.indices()) {
        constexpr auto field = Schema.fields()[index];
        if constexpr (field.required) {
            constexpr auto code = field.kind == field_kind::selector ? parse_errc::missing_command
                                                                     : parse_errc::missing_required_argument;
            if (!state.seen[index])
                return input_error(code, "Missing required argument", missing_context(Schema, field), std::nullopt);
        } else if constexpr (field.min_items != 0) {
            constexpr auto member = field_member<Args, index>();
            if (!state.seen[index] || args.[:member:].size() < field.min_items) {
                constexpr auto reason = static_text{"Expected at least " + to_decimal(field.min_items) +
                                                    (field.min_items == 1 ? " item" : " items")};
                return input_error(parse_errc::missing_required_argument, reason.view(), missing_context(Schema, field),
                                   std::nullopt);
            }
        }
    }
    return {};
}

template <schema Schema, static_text Path, auto Help, typename Args>
scope_result parse_scope(Args &args, token_cursor &cursor) {
    scope_state<Schema> state;
    while (!cursor.empty()) {
        // Raw activation precedes all recognition, including the first separator or help.
        template for (constexpr auto index : Schema.indices()) {
            constexpr auto field = Schema.fields()[index];
            if constexpr (field.kind == field_kind::remainder) {
                constexpr auto position = Schema.position(index);
                if (state.position == position) {
                    constexpr auto context = field.identifier.view();
                    while (!cursor.empty())
                        if (auto result = assign_text<field, index>(args, cursor.take(), context, state.seen[index]);
                            !result)
                            return result;
                    return finish_scope(args, state);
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
                    return parse_long<Schema, Path, Help>(args, cursor, state, token);
                if (token.text.size() > 1 && token.text.front() == '-')
                    return parse_short<Schema, Path, Help>(args, cursor, state, token);
            }
            return parse_positional<Schema, Path, Help>(args, cursor, state, token);
        }();
        if (!result || !std::holds_alternative<std::monostate>(*result))
            return result;
    }
    if constexpr (Schema.suffix_size() != 0) {
        if (!state.pending.empty()) {
            ++state.position; // Leave the vector and use ordinary scalar dispatch for the suffix.
            do {
                if (auto result = parse_positional<Schema, Path, Help>(args, cursor, state, state.pending.pop());
                    !result)
                    return result;
            } while (!state.pending.empty());
        }
    }
    return finish_scope(args, state);
}

template <typename Args, settings Options, auto Help>
parse_result<Args> parse_input(token_cursor cursor) noexcept(nothrow_parse_input<Args, Options>()) {
    Args args{};
    reset_fields<command_schema<Args, Options>>(args);
    auto result =
        parse_scope<command_schema<Args, Options>, command_schema<Args, Options>.names().front(), Help>(args, cursor);
    if (!result)
        return std::unexpected(std::move(result.error()));
    if (auto *help = std::get_if<help_request>(&*result))
        return parse_result<Args>{std::in_place, std::in_place_index<1>, *help};
    if (auto *version = std::get_if<version_request>(&*result))
        return parse_result<Args>{std::in_place, std::in_place_index<2>, std::move(*version)};
    return parse_result<Args>{std::in_place, std::in_place_index<0>, std::move(args)};
}

} // namespace detail

} // namespace clap

#endif
