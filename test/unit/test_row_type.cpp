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

//
// The types used by this test live in nativepg::test_row_type, so that each
// row_traits specialization can be written next to the type it describes:
// an explicit specialization must be declared in a namespace enclosing the
// primary template, which rules out both an anonymous namespace and
// test_row_type itself. Types that require one thus close test_row_type,
// declare the specialization in nativepg, and reopen test_row_type for the
// checks.
//

namespace nativepg {
namespace test_row_type {

//
// Types with no row_traits specialization are rejected
//

struct not_a_row
{
    std::int32_t i;
};
static_assert(!row_type<not_a_row>);

// Non-class types, too. These exercise the short-circuit in the concept:
// the member checks are never reached for them
static_assert(!row_type<int>);
static_assert(!row_type<void>);
static_assert(!row_type<std::string>);

//
// Boost.Describe backed rows are accepted
//

struct described_row
{
    std::int32_t i;
    std::string s;
};
BOOST_DESCRIBE_STRUCT(described_row, (), (i, s))
static_assert(row_type<described_row>);

// row_traits is not looked up through references, pointers or cv-qualification
static_assert(!row_type<described_row&>);
static_assert(!row_type<described_row*>);
static_assert(!row_type<const described_row>);

// A described struct with no members yields an empty member tuple, which is
// accepted: the fold over an empty member pack is true
struct described_empty_row
{
};
BOOST_DESCRIBE_STRUCT(described_empty_row, (), ())
static_assert(row_type<described_empty_row>);

// Only public members are described, so this one is empty, too
struct described_private_row
{
private:
    [[maybe_unused]] std::int32_t i;
};
BOOST_DESCRIBE_STRUCT(described_private_row, (), ())
static_assert(row_type<described_private_row>);

// Described members inherited from a base class: the descriptors
// hold pointers to members of described_base, not of described_derived
struct described_base
{
    std::int32_t base_field;
};
BOOST_DESCRIBE_STRUCT(described_base, (), (base_field))
static_assert(row_type<described_base>);

struct described_derived : described_base
{
    std::string derived_field;
};
BOOST_DESCRIBE_STRUCT(described_derived, (described_base), (derived_field))
static_assert(row_type<described_derived>);

//
// Manual specializations, well-formed
//

// Two members of the row type itself
struct manual_row
{
    std::int32_t i;
    std::string s;
};

}  // namespace test_row_type

template <>
struct row_traits<test_row_type::manual_row>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&test_row_type::manual_row::i>("i"),
        member_descriptor<&test_row_type::manual_row::s>("s"),
    };
};

namespace test_row_type {

static_assert(row_type<manual_row>);

// An empty member tuple
struct empty_tuple_row
{
    std::int32_t i;
};

}  // namespace test_row_type

template <>
struct row_traits<test_row_type::empty_tuple_row>
{
    static constexpr std::tuple<> members{};
};

namespace test_row_type {

static_assert(row_type<empty_tuple_row>);

//
// Base/derived relationships, to exercise pointers to base class members
//

struct base_class
{
    std::int32_t a;
};

struct derived_class : base_class
{
    std::string b;
};

}  // namespace test_row_type

// Well-formed: a pointer to a member declared by an accessible base class
template <>
struct row_traits<test_row_type::derived_class>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&test_row_type::base_class::a>("a"),
        member_descriptor<&test_row_type::derived_class::b>("b"),
    };
};

// Malformed: a pointer to a member of a derived class, used for a base row type
template <>
struct row_traits<test_row_type::base_class>
{
    static constexpr auto members = std::tuple{member_descriptor<&test_row_type::derived_class::b>("b")};
};

namespace test_row_type {

static_assert(row_type<derived_class>);
static_assert(!row_type<base_class>);

// The base class is virtual, which is still reachable
struct virtual_derived_class : virtual base_class
{
    std::string b;
};

}  // namespace test_row_type

template <>
struct row_traits<test_row_type::virtual_derived_class>
{
    static constexpr auto members = std::tuple{member_descriptor<&test_row_type::base_class::a>("a")};
};

namespace test_row_type {

static_assert(row_type<virtual_derived_class>);

// The base class is private, so the member can't be reached
struct private_derived_class : private base_class
{
    std::string b;
};

}  // namespace test_row_type

template <>
struct row_traits<test_row_type::private_derived_class>
{
    static constexpr auto members = std::tuple{member_descriptor<&test_row_type::base_class::a>("a")};
};

namespace test_row_type {

static_assert(!row_type<private_derived_class>);

// The base class is duplicated and non-virtual, so the member is ambiguous
struct left_class : base_class
{
};

struct right_class : base_class
{
};

struct ambiguous_derived_class : left_class, right_class
{
};

}  // namespace test_row_type

template <>
struct row_traits<test_row_type::ambiguous_derived_class>
{
    static constexpr auto members = std::tuple{member_descriptor<&test_row_type::base_class::a>("a")};
};

namespace test_row_type {

static_assert(!row_type<ambiguous_derived_class>);

// A class unrelated to any of the row types above. It has no specialization
// of its own, but is used by the one below
struct unrelated_class
{
    std::int32_t a;
};
static_assert(!row_type<unrelated_class>);

// A pointer to a member of an unrelated class
struct foreign_descriptor_row
{
    std::int32_t i;
};

}  // namespace test_row_type

template <>
struct row_traits<test_row_type::foreign_descriptor_row>
{
    static constexpr auto members = std::tuple{member_descriptor<&test_row_type::unrelated_class::a>("a")};
};

namespace test_row_type {

static_assert(!row_type<foreign_descriptor_row>);

//
// Manual specializations are rejected when members has the wrong shape
//

// No members field
struct no_members_row
{
    std::int32_t i;
};

}  // namespace test_row_type

template <>
struct row_traits<test_row_type::no_members_row>
{
    static constexpr std::int32_t other = 0;
};

namespace test_row_type {

static_assert(!row_type<no_members_row>);

// members is a non-static data member
struct nonstatic_members_row
{
    std::int32_t i;
};

}  // namespace test_row_type

template <>
struct row_traits<test_row_type::nonstatic_members_row>
{
    std::tuple<member_descriptor<&test_row_type::nonstatic_members_row::i>> members;
};

namespace test_row_type {

static_assert(!row_type<nonstatic_members_row>);

// members is not a tuple
struct non_tuple_members_row
{
    std::int32_t i;
};

}  // namespace test_row_type

template <>
struct row_traits<test_row_type::non_tuple_members_row>
{
    static constexpr std::int32_t members = 0;
};

namespace test_row_type {

static_assert(!row_type<non_tuple_members_row>);

// The descriptors are right, but the container is a std::array
struct array_members_row
{
    std::int32_t i;
};

}  // namespace test_row_type

template <>
struct row_traits<test_row_type::array_members_row>
{
    static constexpr std::array members{member_descriptor<&test_row_type::array_members_row::i>("i")};
};

namespace test_row_type {

static_assert(!row_type<array_members_row>);

// The descriptors are right, but the container is a std::pair
struct pair_members_row
{
    std::int32_t i;
    std::int32_t j;
};

}  // namespace test_row_type

template <>
struct row_traits<test_row_type::pair_members_row>
{
    static constexpr std::pair members{
        member_descriptor<&test_row_type::pair_members_row::i>("i"),
        member_descriptor<&test_row_type::pair_members_row::j>("j"),
    };
};

namespace test_row_type {

static_assert(!row_type<pair_members_row>);

// A tuple, but not of member descriptors
struct non_descriptor_members_row
{
    std::int32_t i;
};

}  // namespace test_row_type

template <>
struct row_traits<test_row_type::non_descriptor_members_row>
{
    static constexpr std::tuple<std::int32_t, double> members{};
};

namespace test_row_type {

static_assert(!row_type<non_descriptor_members_row>);

// Only some of the tuple elements are member descriptors
struct mixed_members_row
{
    std::int32_t i;
};

}  // namespace test_row_type

template <>
struct row_traits<test_row_type::mixed_members_row>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&test_row_type::mixed_members_row::i>("i"),
        42,
    };
};

namespace test_row_type {

static_assert(!row_type<mixed_members_row>);

}  // namespace test_row_type
}  // namespace nativepg

int main()
{
    // All checks in this test are static_asserts, so getting here means success
    return boost::report_errors();
}
