//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/core/lightweight_test.hpp>
#include <boost/describe/class.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <tuple>
#include <utility>

#include "nativepg/row_traits.hpp"

using namespace nativepg;

namespace {

//
// Types used by the tests. row_traits specializations for them are placed
// after this namespace, since they must live in namespace nativepg.
//

// No row_traits specialization at all
struct not_a_row
{
    std::int32_t i;
};

// Boost.Describe backend
struct described_row
{
    std::int32_t i;
    std::string s;
};
BOOST_DESCRIBE_STRUCT(described_row, (), (i, s))

// A described struct with no members yields an empty member tuple
struct described_empty_row
{
};
BOOST_DESCRIBE_STRUCT(described_empty_row, (), ())

// Only public members are described, so this one is empty, too
struct described_private_row
{
private:
    std::int32_t i;
};
BOOST_DESCRIBE_STRUCT(described_private_row, (), ())

// Described members inherited from a base class: the descriptors
// hold pointers to members of described_base, not of described_derived
struct described_base
{
    std::int32_t base_field;
};
BOOST_DESCRIBE_STRUCT(described_base, (), (base_field))

struct described_derived : described_base
{
    std::string derived_field;
};
BOOST_DESCRIBE_STRUCT(described_derived, (described_base), (derived_field))

// Manual specializations
struct manual_row
{
    std::int32_t i;
    std::string s;
};

// Base/derived relationships, to exercise pointers to base class members
struct base_class
{
    std::int32_t a;
};

struct derived_class : base_class
{
    std::string b;
};

struct virtual_derived_class : virtual base_class
{
    std::string b;
};

struct private_derived_class : private base_class
{
    std::string b;
};

struct left_class : base_class
{
};

struct right_class : base_class
{
};

// base_class is an ambiguous (non-virtual, duplicated) base here
struct ambiguous_derived_class : left_class, right_class
{
};

// A class unrelated to any of the above
struct unrelated_class
{
    std::int32_t a;
};

// Rows with malformed row_traits specializations
struct no_members_row
{
    std::int32_t i;
};

struct nonstatic_members_row
{
    std::int32_t i;
};

struct non_tuple_members_row
{
    std::int32_t i;
};

struct array_members_row
{
    std::int32_t i;
};

struct pair_members_row
{
    std::int32_t i;
    std::int32_t j;
};

struct non_descriptor_members_row
{
    std::int32_t i;
};

struct mixed_members_row
{
    std::int32_t i;
};

struct empty_tuple_row
{
    std::int32_t i;
};

struct foreign_descriptor_row
{
    std::int32_t i;
};

}  // namespace

//
// row_traits specializations. These must be declared in a namespace enclosing
// the primary template, so they can't live in the anonymous namespace above.
//

// Well-formed: two members of the row type itself
template <>
struct nativepg::row_traits<manual_row>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&manual_row::i>("i"),
        member_descriptor<&manual_row::s>("s"),
    };
};

// Well-formed: an empty member tuple
template <>
struct nativepg::row_traits<empty_tuple_row>
{
    static constexpr std::tuple<> members{};
};

// Well-formed: a pointer to a member declared by an accessible base class
template <>
struct nativepg::row_traits<derived_class>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&base_class::a>("a"),
        member_descriptor<&derived_class::b>("b"),
    };
};

// Well-formed: the base class is virtual, which is still reachable
template <>
struct nativepg::row_traits<virtual_derived_class>
{
    static constexpr auto members = std::tuple{member_descriptor<&base_class::a>("a")};
};

// Malformed: the base class is private, so the member can't be reached
template <>
struct nativepg::row_traits<private_derived_class>
{
    static constexpr auto members = std::tuple{member_descriptor<&base_class::a>("a")};
};

// Malformed: the base class is duplicated, so the member is ambiguous
template <>
struct nativepg::row_traits<ambiguous_derived_class>
{
    static constexpr auto members = std::tuple{member_descriptor<&base_class::a>("a")};
};

// Malformed: a pointer to a member of a derived class, used for a base row type
template <>
struct nativepg::row_traits<base_class>
{
    static constexpr auto members = std::tuple{member_descriptor<&derived_class::b>("b")};
};

// Malformed: a pointer to a member of an unrelated class
template <>
struct nativepg::row_traits<foreign_descriptor_row>
{
    static constexpr auto members = std::tuple{member_descriptor<&unrelated_class::a>("a")};
};

// Malformed: no members field
template <>
struct nativepg::row_traits<no_members_row>
{
    static constexpr std::int32_t other = 0;
};

// Malformed: members is a non-static data member
template <>
struct nativepg::row_traits<nonstatic_members_row>
{
    std::tuple<member_descriptor<&nonstatic_members_row::i>> members;
};

// Malformed: members is not a tuple
template <>
struct nativepg::row_traits<non_tuple_members_row>
{
    static constexpr std::int32_t members = 0;
};

// Malformed: the descriptors are right, but the container is a std::array
template <>
struct nativepg::row_traits<array_members_row>
{
    static constexpr std::array members{member_descriptor<&array_members_row::i>("i")};
};

// Malformed: the descriptors are right, but the container is a std::pair
template <>
struct nativepg::row_traits<pair_members_row>
{
    static constexpr std::pair members{
        member_descriptor<&pair_members_row::i>("i"),
        member_descriptor<&pair_members_row::j>("j"),
    };
};

// Malformed: a tuple, but not of member descriptors
template <>
struct nativepg::row_traits<non_descriptor_members_row>
{
    static constexpr std::tuple<std::int32_t, double> members{};
};

// Malformed: only some of the tuple elements are member descriptors
template <>
struct nativepg::row_traits<mixed_members_row>
{
    static constexpr auto members = std::tuple{member_descriptor<&mixed_members_row::i>("i"), 42};
};

namespace {

//
// Types with no row_traits specialization are rejected
//
static_assert(!row_type<not_a_row>);
static_assert(!row_type<unrelated_class>);

// Non-class types, too. These exercise the short-circuit in the concept:
// the member checks are never reached for them
static_assert(!row_type<int>);
static_assert(!row_type<void>);
static_assert(!row_type<std::string>);

// row_traits is not looked up through references, pointers or cv-qualification
static_assert(!row_type<described_row&>);
static_assert(!row_type<described_row*>);
static_assert(!row_type<const described_row>);

//
// Boost.Describe backed rows are accepted
//
static_assert(row_type<described_row>);

// A row with no fields is accepted: the fold over an empty member pack is true
static_assert(row_type<described_empty_row>);
static_assert(row_type<described_private_row>);

// Inherited members produce descriptors holding pointers to the base class,
// which must still be accepted for the derived row type
static_assert(row_type<described_base>);
static_assert(row_type<described_derived>);

//
// Manual specializations are accepted when well-formed
//
static_assert(row_type<manual_row>);
static_assert(row_type<empty_tuple_row>);

// Pointers to members of a base class
static_assert(row_type<derived_class>);
static_assert(row_type<virtual_derived_class>);

//
// Manual specializations are rejected when a descriptor doesn't
// apply to the row type
//
static_assert(!row_type<private_derived_class>);
static_assert(!row_type<ambiguous_derived_class>);
static_assert(!row_type<base_class>);
static_assert(!row_type<foreign_descriptor_row>);

//
// Manual specializations are rejected when members has the wrong shape
//
static_assert(!row_type<no_members_row>);
static_assert(!row_type<nonstatic_members_row>);
static_assert(!row_type<non_tuple_members_row>);
static_assert(!row_type<array_members_row>);
static_assert(!row_type<pair_members_row>);
static_assert(!row_type<non_descriptor_members_row>);
static_assert(!row_type<mixed_members_row>);

}  // namespace

int main()
{
    // All checks in this test are static_asserts, so getting here means success
    return boost::report_errors();
}
