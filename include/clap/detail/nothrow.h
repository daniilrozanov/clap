#ifndef CLAP_DETAIL_NOTHROW_H
#define CLAP_DETAIL_NOTHROW_H

#include <clap/detail/conversion.h>
#include <clap/detail/schema.h>
#include <clap/settings.h>

#include <concepts>
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace clap::detail {

template <typename T>
inline constexpr bool nothrow_conversion = requires(std::string_view text) {
    { scanner<T>::scan(text) } noexcept;
};

template <field_record Field>
inline constexpr bool nothrow_text_assignment = [] consteval {
    using Receiver = [:std::meta::type_of(Field.member):];
    using T = [:Field.value_type:];
    if constexpr (Field.shape == receiver_shape::collection)
        return nothrow_conversion<T> && noexcept(std::declval<Receiver &>().clear()) &&
               noexcept(std::declval<Receiver &>().push_back(std::declval<T &&>()));
    else
        return nothrow_conversion<T> && std::is_nothrow_assignable_v<Receiver &, T &&>;
}();

template <field_record Field, binding_record Binding>
inline constexpr bool nothrow_binding = [] consteval {
    using Receiver = [:std::meta::type_of(Field.member):];
    using T = [:Field.value_type:];
    if constexpr (Binding.action == binding_action::value)
        return nothrow_text_assignment<Field>;
    else if constexpr (Binding.action == binding_action::increment)
        return requires(Receiver &field) {
            { ++field } noexcept;
        };
    else if constexpr (std::same_as<T, std::string>)
        return noexcept(std::declval<Receiver &>() = T{[:Binding.constant:].view()});
    else
        return noexcept(std::declval<Receiver &>() = static_cast<T>([:Binding.constant:]));
}();

template <schema Schema>
consteval bool nothrow_schema() {
    using Args = [:Schema.type():];
    if constexpr (!noexcept(Args{}) || !std::is_nothrow_move_constructible_v<Args>)
        return false;
    template for (constexpr auto field : Schema.fields()) {
        using Receiver = [:std::meta::type_of(field.member):];
        if constexpr (field.kind == field_kind::selector) {
            template for (constexpr auto command : Schema.commands()) {
                if constexpr (!nothrow_schema<*command.child>())
                    return false;
            }
        } else if constexpr (field.kind == field_kind::remainder) {
            if constexpr (!noexcept(std::declval<Receiver &>().clear()) ||
                          !noexcept(std::declval<Receiver &>().emplace_back(std::declval<std::string_view>())))
                return false;
        } else if constexpr (field.kind == field_kind::positional) {
            if constexpr (!nothrow_text_assignment<field>)
                return false;
        } else {
            template for (constexpr auto binding : Schema.bindings(field)) {
                if constexpr (!nothrow_binding<field, binding>)
                    return false;
            }
        }
    }
    return true;
}

template <typename Args, settings Options>
consteval bool nothrow_parse_input() {
    return nothrow_schema<command_schema<Args, Options>>();
}

} // namespace clap::detail

namespace clap {

// TODO: Keep this exception-analysis helper internal; settle its placement without making it a public API.
template <typename Args, settings Settings = settings{}>
concept nothrow_parseable = detail::nothrow_parse_input<Args, Settings>();

} // namespace clap

#endif
