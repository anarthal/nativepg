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

#include <array>
#include <concepts>
#include <cstddef>
#include <span>
#include <string_view>
#include <tuple>
#include <type_traits>

namespace nativepg {

namespace detail {
struct row_traits_is_unspecialized
{
};

// Gets the member type, given a pointer-to-data-member type
template <class T>
struct member_object_type;

template <class Object, class Member>
struct member_object_type<Member Object::*>
{
    using type = Member;
};
}  // namespace detail

// Should fields be mapped by name or by position?
enum class mapping_mode
{
    by_name,
    by_position,
};

// A type can be used as a row_type (i.e. as a target for into() and resultset_callback)
//   only if this trait is specialized for the type. The trait provides
//   metadata, so the library knows what fields to expect, their names and their types.
// Most of the time, the trait is implemented indirectly through a reflection backend.
// The following backends are currently supported:
//   - Boost.Describe. The trait is implemented for types with has_describe_members<T>::value == true.
//   - (TODO: implement this) std::tuple
//   - (TODO: implement this) C++26 reflection
// You can also implement the trait manually. (TODO: elaborate on why would anyone do this).
// A specialized row_traits should have a static constexpr 'members' tuple with member_descriptor
//   instantiations describing all the fields to be mapped in the C++ data structure, and
//   the corresponding field names that the query will produce. For example, to map a type employee
//   with members employee::id and employee::name to database fields 'Id' and 'Name':
//
//   template <> struct row_traits <employee> {
//       static constexpr auto map_by = mapping_mode::by_name;
//       static constexpr auto members = std::tuple{
//           member_descriptor<&employee::id>{"Id"},
//           member_descriptor<&employee::name>{"Name"},
//       };
//   };
//
// You might also map fields by position. In this case, you should have a
//   tie() static function that, given an instance of your row type,
//   returns a std::tuple with references to the row fields, in the order
//   they will appear in the query:
//
//   template <> struct row_traits <employee> {
//       static constexpr auto map_by = mapping_mode::by_position;
//       static constexpr auto tie(employee& emp) {
//           return std::tie(emp.id, emp.name);
//       }
//   };
//
// Note that names need not match the corresponding C++ member identifiers,
//   although this is often a reasonable choice.
template <class T>
struct row_traits : detail::row_traits_is_unspecialized
{
};

// Describes a mapping between a C++ object member and a field in a database query.
// To be used with row_traits.
// Member must be a pointer-to-data-member identifying the field.
// name must be the field name expected in the database query,
//   and doesn't need to match the C++ member name. It can be any valid Postgres identifier.
// TODO: should be member_mapping?
template <auto Member>
    requires std::is_member_object_pointer_v<decltype(Member)>
struct member_descriptor
{
    using type = typename detail::member_object_type<decltype(Member)>::type;
    static constexpr auto member = Member;

    std::string_view name;
};

namespace detail {

// Can MemPtr be used as a pointer-to-member to a T object?
// The member may have been declared by a base class of T.
template <class T, auto MemPtr>
inline constexpr bool is_member_object_pointer_of_v = requires(T& row) { row.*MemPtr; };

// Is Members a std::tuple of member_descriptors, all of them applicable to a T object?
template <class T, class Members>
inline constexpr bool is_member_tuple_v = false;

template <class T, auto... MemPtr>
inline constexpr bool is_member_tuple_v<
    T,
    std::tuple<member_descriptor<MemPtr>...>> = (is_member_object_pointer_of_v<T, MemPtr> && ...);

// Are all the given field names distinct? Quadratic, but N is small and
// string_view has no constexpr-friendly ordering we could sort by cheaply
constexpr bool names_are_unique(std::span<const std::string_view> names)
{
    for (std::size_t i = 0u; i < names.size(); ++i)
    {
        for (std::size_t j = i + 1u; j < names.size(); ++j)
        {
            if (names[i] == names[j])
                return false;
        }
    }
    return true;
}

// Do the descriptors in row_traits<T>::members declare distinct field names?
// Only valid if T passed the is_member_tuple_v check
template <class T>
inline constexpr bool row_names_are_unique_v = std::apply(
    [](const auto&... descriptors) {
        std::array<std::string_view, sizeof...(descriptors)> names{descriptors.name...};
        return names_are_unique(names);
    },
    row_traits<T>::members
);

}  // namespace detail

// A type satisfies this concept if it may be used as a row type - that is,
// as the target of into() or resultset_callback().
// TODO: add checking for positional
template <class T>
concept row_type =
    // If this concept is not satisfied, your type does not have the required
    // row_traits specialization. If you are relying on Boost.Describe, check that
    // the BOOST_DESCRIBE_STRUCT invocation for your type is visible at this point.
    !std::derived_from<row_traits<T>, detail::row_traits_is_unspecialized> &&

    (requires (T& row) {
        // TODO: fix this at some point
        row_traits<T>::tie(row);
    } || requires {
        // If you are seeing an error message pointing to this expression, your
        // row_traits specialization is missing a members data member.
        row_traits<T>::members;

        // If you are seeing an error message pointing to this expression, members is
        // a non-static data member. Declare it as static constexpr.
        requires !std::is_member_pointer_v<decltype(&row_traits<T>::members)>;

        // If you are seeing an error message pointing to this expression, members is
        // not a std::tuple of member_descriptor objects, or one of the descriptors
        // refers to a member that does not belong to your row type.
        requires detail::is_member_tuple_v<T, std::remove_cv_t<decltype(row_traits<T>::members)>>;

        // If you are seeing an error message pointing to this expression, two or more
        // of your descriptors declare the same field name. Field names identify the
        // query fields to map, so they must be unique within a row type.
        requires detail::row_names_are_unique_v<T>;
    });

// Support for Boost.Describe
// TODO: do we want this included by default?
// TODO: matching by position
// TODO: Describe gains support for reflection in 1.93, and has_describe_members
//   now returns true even if BOOST_DESCRIBE_STRUCT was not used.
//   We should use is_explicitly_described, but it doesn't exist yet.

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
    inline static constexpr auto map_by = mapping_mode::by_name;
    inline static constexpr auto members = detail::make_describe_members<T>();
};

// Tuples
template <class... Ts>
struct row_traits<std::tuple<Ts...>>
{
    inline static constexpr auto map_by = mapping_mode::by_position;
    static constexpr auto tie(std::tuple<Ts...>& obj)
    {
        return std::apply([](auto&... refs) { return std::tuple<Ts&...>{refs...}; }, obj);
    }
};

}  // namespace nativepg

#endif
