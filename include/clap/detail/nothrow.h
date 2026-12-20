#ifndef CLAP_DETAIL_NOTHROW_H
#define CLAP_DETAIL_NOTHROW_H

#include <clap/detail/conversion.h>
#include <clap/detail/schema.h>
#include <clap/settings.h>

#include <concepts>
#include <cstddef>
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

namespace clap::detail {

template <typename T>
inline constexpr bool nothrow_conversion = requires(std::string_view text) {
    { scanner<T>::scan(text) } noexcept;
};

template <typename Args, field_record Field>
inline constexpr bool nothrow_text_assignment = [] consteval {
    using Receiver = field_receiver<Args, Field>;
    using T = field_value<Args, Field>;
    if constexpr (receiver_traits<Receiver>::shape == receiver_shape::collection)
        return nothrow_conversion<T> && noexcept(std::declval<Receiver &>().clear()) &&
               noexcept(std::declval<Receiver &>().push_back(std::declval<T &&>()));
    else
        return nothrow_conversion<T> && std::is_nothrow_assignable_v<Receiver &, T &&>;
}();

template <typename Args, field_record Field, binding_record Binding>
inline constexpr bool nothrow_binding = [] consteval {
    using Receiver = field_receiver<Args, Field>;
    using T = field_value<Args, Field>;
    if constexpr (Binding.action == binding_action::value)
        return nothrow_text_assignment<Args, Field>;
    else if constexpr (Binding.action == binding_action::increment)
        return requires(Receiver &field) {
            { ++field } noexcept;
        };
    else {
        constexpr auto constant = binding_constant(field_member<Args, Field>(), Binding);
        if constexpr (std::same_as<T, std::string>)
            return noexcept(std::declval<Receiver &>() = T{[:constant:].view()});
        else
            return noexcept(std::declval<Receiver &>() = static_cast<T>([:constant:]));
    }
}();

template <typename Args, schema Schema>
consteval bool nothrow_schema() {
    if constexpr (!noexcept(Args{}) || !std::is_nothrow_move_constructible_v<Args>)
        return false;
    template for (constexpr auto index : Schema.indices()) {
        constexpr auto field = Schema.fields()[index];
        if constexpr (field.kind == field_kind::selector) {
            using Receiver = field_receiver<Args, field>;
            template for (constexpr auto command : Schema.commands()) {
                using Child = std::variant_alternative_t<command.alternative, Receiver>;
                if constexpr (!nothrow_schema<Child, *command.child>())
                    return false;
            }
        } else if constexpr (field.kind == field_kind::positional || field.kind == field_kind::remainder) {
            if constexpr (!nothrow_text_assignment<Args, field>)
                return false;
        } else {
            template for (constexpr auto binding : Schema.bindings(field)) {
                if constexpr (!nothrow_binding<Args, field, binding>)
                    return false;
            }
        }
    }
    return true;
}

template <typename Args, settings Options>
consteval bool nothrow_parse_input() {
    return nothrow_schema<Args, command_schema<Args, Options>>();
}

} // namespace clap::detail

namespace clap {

// TODO: Keep this exception-analysis helper internal; settle its placement without making it a public API.
template <typename Args, settings Settings = settings{}>
concept nothrow_parseable = detail::nothrow_parse_input<Args, Settings>();

} // namespace clap

#endif
