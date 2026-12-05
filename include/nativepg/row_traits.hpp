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

#include <array>
#include <concepts>
#include <cstddef>
#include <span>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

/// The nativepg namespace (this comment is required by MrDocs).
namespace nativepg {

namespace detail {
struct row_traits_is_unspecialized
{
};
}  // namespace detail

/**
 * @brief Should fields be mapped by name or by position?
 *
 * Used by @ref row_traits specializations to state how the fields in a
 * database query should be matched against the members of a C++ row type.
 */
enum class mapping_mode
{
    /// Fields are matched using the field names that the server reports.
    by_name,

    /// Fields are matched using their position within the query.
    by_position,
};

/**
 * @brief Metadata describing how to map a database query row into a C++ type.
 *
 * A type can be used as a @ref row_type (i.e. as a target for `into()` and
 * `resultset_callback`) only if this trait is specialized for the type.
 * The trait provides metadata, so the library knows what fields to expect,
 * their names and their types.
 *
 * Most of the time, the trait is implemented indirectly through a reflection
 * backend. The following backends are currently supported:
 *
 * @li Boost.Describe. The trait is implemented for types with
 *     `boost::describe::has_describe_members<T>::value == true`.
 * @li `std::tuple`, mapped by position.
 * @li (TODO: implement this) C++26 reflection.
 *
 * You can also implement the trait manually.
 * (TODO: elaborate on why would anyone do this).
 *
 * A specialized `row_traits` should have a `static constexpr` `map_by` member to
 * tell whether you want matching by name (looking at the field descriptions that
 * the database sends us) or by position. In any case, it should have a
 * `static constexpr` `mappings` tuple with @ref field_mapping instantiations
 * describing all the fields to be mapped in the C++ data structure, and the
 * corresponding field names that the query will produce.
 *
 * When dealing with struct members, @ref member can be used to create
 * @ref field_mapping objects easily. For example, to map a type `employee`
 * with members `employee::id` and `employee::name` to database fields
 * `Id` and `Name`:
 *
 * @code
 * template <>
 * struct nativepg::row_traits<employee>
 * {
 *     static constexpr auto map_by = mapping_mode::by_name;
 *     static constexpr auto mappings = std::tuple{
 *         member<&employee::id>("Id"),
 *         member<&employee::name>("Name"),
 *     };
 * };
 * @endcode
 *
 * Note that names need not match the corresponding C++ member identifiers,
 * although this is often a reasonable choice.
 *
 * For positional mapping, names must be omitted:
 *
 * @code
 * template <>
 * struct nativepg::row_traits<employee>
 * {
 *     static constexpr auto map_by = mapping_mode::by_position;
 *     static constexpr auto mappings = std::tuple{
 *         member<&employee::id>(),
 *         member<&employee::name>(),
 *     };
 * };
 * @endcode
 *
 * You might also create @ref field_mapping instances manually.
 * See @ref field_mapping for more info.
 *
 * @tparam T The C++ type to be used as a row type.
 */
template <class T>
struct row_traits : detail::row_traits_is_unspecialized
{
};

/**
 * @brief Additional options for mappings by name.
 *
 * Stored in @ref field_mapping objects. These options are only relevant when
 * the containing @ref row_traits specialization uses @ref mapping_mode::by_name.
 */
struct by_name_options
{
    /// The name of the field, as returned by the database query.
    std::string_view name;

    /**
     * @brief Compares two objects for equality.
     *
     * @par Exception safety
     * No-throw guarantee.
     *
     * @relates by_name_options
     */
    friend constexpr bool operator==(const by_name_options& lhs, const by_name_options& rhs) = default;
};

/**
 * @brief Describes a mapping between a field in a database query and a field in a C++ row object.
 *
 * To be used with @ref row_traits.
 *
 * Mappings for data members can be created using @ref member. Creating them
 * manually is only required when the C++ field to be mapped is not a plain
 * data member of the row type (for instance, when it is a member of a
 * nested object).
 *
 * @tparam Accessor A function object that, given a reference to a row object,
 *         returns a non-const lvalue reference representing the C++ object to
 *         map the field to. See @ref member_accessor for an example.
 */
template <class Accessor>
struct field_mapping
{
    /// The type of the accessor used by this mapping.
    using accessor_type = Accessor;

    /// Retrieves a reference to the C++ object mapped to the database field, given a row object.
    [[no_unique_address]] Accessor accessor;

    /**
     * @brief Options that only apply when mapping fields by name.
     *
     * When matching by position, this must be left default-constructed.
     */
    by_name_options name_options;
};

// TODO: make this private?
/**
 * @brief A function object that accesses a data member of a row object.
 *
 * Suitable to use as the `Accessor` template argument in @ref field_mapping.
 * This is the accessor type employed by @ref member.
 *
 * @tparam Member A pointer-to-data-member identifying the field to access.
 */
template <auto Member>
    requires std::is_member_object_pointer_v<decltype(Member)>
struct member_accessor
{
    /**
     * @brief Returns a reference to the member within `obj`.
     *
     * Does not participate in overload resolution unless `Member` can be
     * applied to a `RowType` object.
     *
     * @par Exception safety
     * No-throw guarantee.
     *
     * @par Object lifetimes
     * The returned reference is valid as long as `obj` is alive.
     *
     * @tparam RowType The type of the row object to access. `Member` must be
     *         applicable to objects of this type.
     * @param obj The row object to access.
     * @returns A non-const lvalue reference to the relevant member of `obj`.
     */
    template <class RowType>
    constexpr auto operator()(RowType& obj) const noexcept -> decltype(obj.*Member)
    {
        return obj.*Member;
    }
};

/**
 * @brief Creates a @ref field_mapping for a data member of the row type.
 *
 * The returned object maps the passed `Member` (C++)
 * to the query field identified by `name`.
 * Leave the name empty or unspecified when using positional matching.
 *
 * @par Exception safety
 * No-throw guarantee.
 *
 *
 * @tparam Member A pointer-to-data-member identifying the field.
 * @param name The field name expected in the database query. It doesn't need to
 *        match the C++ member name, and can be any valid Postgres identifier.
 *        It must be left empty when mapping by position.
 * @returns A @ref field_mapping object describing the mapping.
 */
template <auto Member>
    requires std::is_member_object_pointer_v<decltype(Member)>
constexpr auto member(std::string_view name = {})
{
    return field_mapping<member_accessor<Member>>{
        .accessor = {},
        .name_options = {.name = name},
    };
}

namespace detail {

template <class T>
concept is_nonconst_lvalue_reference = std::is_lvalue_reference_v<T> &&
                                       !std::is_const_v<std::remove_reference_t<T>>;

// Can Accessor be used to retrieve a field from a RowType object?
template <class Accessor, class RowType>
concept is_accessor_for = requires(const Accessor& accessor, RowType& row) {
    { accessor(row) } -> is_nonconst_lvalue_reference;
};

// Is Mappings a std::tuple of field_mappings, all of them applicable to a T object?
template <class T, class Mappings>
inline constexpr bool is_mapping_tuple_v = false;

template <class T, class... Accessors>
inline constexpr bool
    is_mapping_tuple_v<T, std::tuple<field_mapping<Accessors>...>> = (is_accessor_for<Accessors, T> && ...);

// Are all the given field names distinct? Quadratic, but N is small, and this
// keeps us from including <algorithm> in a public header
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

constexpr bool name_options_are_default(std::span<const by_name_options> opts)
{
    for (const auto& opt : opts)
    {
        if (opt != by_name_options{})
            return false;
    }
    return true;
}

// Do the mappings in row_traits<T>::mappings declare distinct field names?
// Only valid if T passed the is_mapping_tuple_v check
template <class T>
inline constexpr bool row_names_are_unique_v = std::apply(
    [](const auto&... mappings) {
        std::array<std::string_view, sizeof...(mappings)> names{mappings.name_options.name...};
        return names_are_unique(names);
    },
    row_traits<T>::mappings
);

// Do the mappings in row_traits<T>::mappings have a default-constructed name_options?
// Only valid if T passed the is_mapping_tuple_v check
template <class T>
inline constexpr bool row_name_options_are_default_v = std::apply(
    [](const auto&... mappings) {
        std::array<by_name_options, sizeof...(mappings)> opts{mappings.name_options...};
        return name_options_are_default(opts);
    },
    row_traits<T>::mappings
);

}  // namespace detail

/**
 * @brief A type satisfies this concept if it may be used as a row type (e.g. for `into()`).
 *
 * A type satisfies this concept if @ref row_traits has been specialized for it,
 * and the specialization is well-formed.
 */
template <class T>
concept row_type =
    // If this concept is not satisfied, your type does not have the required
    // row_traits specialization. If you are relying on Boost.Describe, check that
    // the BOOST_DESCRIBE_STRUCT invocation for your type is visible at this point.
    !std::derived_from<row_traits<T>, detail::row_traits_is_unspecialized> &&

    requires {
        // If you are seeing an error message pointing to this expression, your
        // row_traits specialization is missing a 'map_by' static constexpr member,
        // or it has the wrong type
        { row_traits<T>::map_by } -> std::convertible_to<mapping_mode>;

        // If you are seeing an error message pointing to this expression, map_by is
        // a non-static data member. Declare it as static constexpr.
        requires !std::is_member_pointer_v<decltype(&row_traits<T>::map_by)>;

        // If you are seeing an error message pointing to this expression, your
        // row_traits specialization is missing a mappings data member.
        row_traits<T>::mappings;

        // If you are seeing an error message pointing to this expression, mappings is
        // a non-static data member. Declare it as static constexpr.
        requires !std::is_member_pointer_v<decltype(&row_traits<T>::mappings)>;

        // If you are seeing an error message pointing to this expression, mappings is
        // not a std::tuple of field_mapping objects, or one of the mappings has an
        // accessor with an invalid signature.
        // A common cause is an accessor declared to return auto rather than auto&.
        requires detail::is_mapping_tuple_v<T, std::remove_cv_t<decltype(row_traits<T>::mappings)>>;

        // clang-format off
        // NOTE: this requirement must come after the is_mapping_tuple_v one, since
        // row_names_are_unique_v is only well-formed for types that passed it.
        requires(
            // If you are seeing an error message pointing to this expression, you are mapping by_name
            // and two or more of your mappings declare the same field name. Field names identify the
            // query fields to map, so they must be unique within a row type.
            row_traits<T>::map_by == mapping_mode::by_name && detail::row_names_are_unique_v<T>
        ) || (
            // If you are seeing an error message pointing to this expression, you are mapping by position,
            // but you specified a non-default-constructed by_name_options.
            row_traits<T>::map_by == mapping_mode::by_position &&
            detail::row_name_options_are_default_v<T>
        );
        // clang-format on
    };

// Support for Boost.Describe
// TODO: do we want this included by default?
// TODO: matching by position
// TODO: Describe gains support for reflection in 1.93, and has_describe_members
//   now returns true even if BOOST_DESCRIBE_STRUCT was not used.
//   We should use is_explicitly_described, but it doesn't exist yet.

namespace detail {

template <template <class...> class L, class... Descriptors>
constexpr auto make_describe_mappings(L<Descriptors...>)
{
    return std::tuple{member<Descriptors::pointer>(Descriptors::name)...};
}

}  // namespace detail

// Specialization for Boost.Describe
template <class T>
    requires(boost::describe::has_describe_members<T>::value)
struct row_traits<T>
{
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = detail::make_describe_mappings(
        boost::describe::describe_members<T, boost::describe::mod_public | boost::describe::mod_inherited>{}
    );
};

// Tuples

namespace detail {

template <std::size_t I>
struct tuple_accessor
{
    // Returns a reference to the I-th member of the given tuple.
    template <class... Ts>
    constexpr auto& operator()(std::tuple<Ts...>& obj) const noexcept
    {
        return std::get<I>(obj);
    }
};

template <std::size_t... Is>
constexpr auto make_tuple_mappings(std::index_sequence<Is...>)
{
    return std::tuple{field_mapping<tuple_accessor<Is>>{}...};
}

}  // namespace detail

// Specialization for tuples
template <class... Ts>
struct row_traits<std::tuple<Ts...>>
{
    static constexpr auto map_by = mapping_mode::by_position;
    static constexpr auto mappings = detail::make_tuple_mappings(std::index_sequence_for<Ts...>());
};

}  // namespace nativepg

#endif
