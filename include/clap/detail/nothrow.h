#ifndef CLAP_DETAIL_NOTHROW_H
#define CLAP_DETAIL_NOTHROW_H

#include <clap/detail/argument.h>
#include <clap/detail/conversion.h>
#include <clap/detail/schema.h>
#include <clap/settings.h>

#include <concepts>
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

template <std::meta::info Member, settings Options>
inline constexpr bool nothrow_text_assignment = [] consteval {
    using Field = [:std::meta::type_of(Member):];
    using T = [:argument(Member, Options).arg_type:];
    if constexpr (argument(Member, Options).shape == receiver_shape::collection)
        return nothrow_conversion<T> && noexcept(std::declval<Field &>().clear()) &&
               noexcept(std::declval<Field &>().push_back(std::declval<T &&>()));
    else
        return nothrow_conversion<T> && std::is_nothrow_assignable_v<Field &, T &&>;
}();

template <std::meta::info Member, parse_binding Binding, settings Options>
inline constexpr bool nothrow_binding = [] consteval {
    using Field = [:std::meta::type_of(Member):];
    using T = [:argument(Member, Options).arg_type:];
    if constexpr (Binding.action == argument::Action::Value)
        return nothrow_text_assignment<Member, Options>;
    else if constexpr (Binding.action == argument::Action::Increment)
        return requires(Field &field) {
            { ++field } noexcept;
        };
    else if constexpr (std::same_as<T, std::string>)
        return noexcept(std::declval<Field &>() = T{[:Binding.constant:].view()});
    else
        // noexcept(assignment) is ill-formed for vector<bool> so requires used instead
        return requires(Field &field) {
            { field = static_cast<T>([:Binding.constant:]) } noexcept;
        };
}();

template <typename Args, settings Options>
consteval bool nothrow_parse_input() {
    if constexpr (!noexcept(Args{}) || !std::is_nothrow_move_constructible_v<Args>)
        return false;
    template for (constexpr auto field : parse_fields<Args, Options>()) {
        using Field = [:std::meta::type_of(field.member):];
        if constexpr (argument(field.member, Options).kind == argument::Kind::Selector) {
            template for (constexpr auto child :
                          std::define_static_array(std::meta::template_arguments_of(std::meta::dealias(^^Field)))) {
                using Child = [:child:];
                if constexpr (!std::same_as<Child, std::monostate>)
                    if constexpr (!nothrow_parse_input<Child, Options>())
                        return false;
            }
        } else if constexpr (argument(field.member, Options).kind == argument::Kind::Remainder) {
            if constexpr (!noexcept(std::declval<Field &>().clear()) ||
                          !noexcept(std::declval<Field &>().emplace_back(std::declval<std::string_view>())))
                return false;
        } else if constexpr (argument(field.member, Options).kind == argument::Kind::Positional) {
            if constexpr (!nothrow_text_assignment<field.member, Options>)
                return false;
        } else {
            template for (constexpr auto binding : parse_bindings(field.member, Options)) {
                if constexpr (!nothrow_binding<field.member, binding, Options>)
                    return false;
            }
        }
    }
    return true;
}

} // namespace clap::detail

namespace clap {

// TODO: Keep this exception-analysis helper internal; settle its placement without making it a public API.
template <typename Args, settings Settings = settings{}>
concept nothrow_parseable = detail::nothrow_parse_input<Args, Settings>();

} // namespace clap

#endif
