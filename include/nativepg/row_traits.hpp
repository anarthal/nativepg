//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_ROW_TRAITS_HPP
#define NATIVEPG_ROW_TRAITS_HPP

#include <boost/describe/members.hpp>
#include <boost/describe/modifiers.hpp>
#include <boost/mp11/list.hpp>
#include <boost/mp11/tuple.hpp>

#include <string_view>
#include <tuple>
#include <type_traits>

namespace nativepg {

namespace detail {
struct row_traits_is_unspecialized
{
};

// Decomposes a pointer-to-data-member type into the class and member types
template <class T>
struct member_pointer_traits;

template <class Object, class Member>
struct member_pointer_traits<Member Object::*>
{
    using object_type = Object;
    using member_type = Member;
};
}  // namespace detail

template <class T>
struct row_traits : detail::row_traits_is_unspecialized
{
};

template <auto Member>
    requires std::is_member_object_pointer_v<decltype(Member)>
struct member_descriptor
{
    using type = typename detail::member_pointer_traits<decltype(Member)>::member_type;
    static constexpr auto member = Member;

    std::string_view name;
};

// Support for Boost.Describe
// TODO: do we want this included by default?
// TODO: matching by position

namespace detail {

template <class RowType>
constexpr auto make_describe_members()
{
    using namespace boost::describe;
    using namespace boost::mp11;
    using row_members = describe_members<RowType, mod_public | mod_inherited>;
    using members_as_tuple = mp_rename<row_members, std::tuple>;
    return tuple_transform(
        [](auto d) {
            using D = decltype(d);
            return member_descriptor<D::pointer>(D::name);
        },
        members_as_tuple{}
    );
}

}  // namespace detail

template <class T>
    requires(boost::describe::has_describe_members<T>::value)
struct row_traits<T>
{
    inline static constexpr auto members = detail::make_describe_members<T>();
};

}  // namespace nativepg

#endif
