//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <cstdint>
#include <string>
#include <tuple>

#include "nativepg/row_traits.hpp"

using namespace nativepg;

//
// The types used by this test live in nativepg::test_row_type, so that each
// row_traits specialization can be written next to the type it describes:
// an explicit specialization must be declared in a namespace enclosing the
// primary template, which rules out both an anonymous namespace and
// test_row_type itself. Types that require one thus close test_row_type,
// declare the specialization in nativepg, and reopen test_row_type for the
// checks.
//

// Types with no row_traits specialization are rejected
namespace {
struct not_a_row
{
    std::int32_t i;
};
}  // namespace

static_assert(!row_type<not_a_row>);

// Non-class types are rejected
static_assert(!row_type<int>);
static_assert(!row_type<void>);
static_assert(!row_type<std::string>);

// Two members of the row type itself
namespace {
struct aggregate_row
{
    std::int32_t i;
    std::string s;
};
}  // namespace

template <>
struct nativepg::row_traits<aggregate_row>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&aggregate_row::i>("i"),
        member_descriptor<&aggregate_row::s>("s"),
    };
};
static_assert(row_type<aggregate_row>);

// A row with no members
namespace {
struct empty_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<empty_row>
{
    static constexpr std::tuple<> members{};
};
static_assert(row_type<empty_row>);

// Base/derived relationships, to exercise pointers to base class members
namespace {
struct base_class
{
    std::int32_t a;
};

struct derived_class : base_class
{
    std::string b;
};
}  // namespace

// Well-formed: a pointer to a member declared by an accessible base class
template <>
struct nativepg::row_traits<derived_class>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&base_class::a>("a"),
        member_descriptor<&derived_class::b>("b"),
    };
};
static_assert(row_type<derived_class>);

// Malformed: a pointer to a member of a derived class, used for a base row type
template <>
struct nativepg::row_traits<base_class>
{
    static constexpr auto members = std::tuple{member_descriptor<&derived_class::b>("b")};
};
static_assert(!row_type<base_class>);

// Virtual bases work
namespace {
struct virtual_derived_class : virtual base_class
{
    std::string b;
};
}  // namespace

template <>
struct nativepg::row_traits<virtual_derived_class>
{
    static constexpr auto members = std::tuple{member_descriptor<&base_class::a>("a")};
};
static_assert(row_type<virtual_derived_class>);

// Base class accessibility is accounted for
namespace {
struct private_derived_class : private base_class
{
    std::string b;
};
}  // namespace

template <>
struct nativepg::row_traits<private_derived_class>
{
    static constexpr auto members = std::tuple{member_descriptor<&base_class::a>("a")};
};
static_assert(!row_type<private_derived_class>);

// If the member is ambiguous, the concept is not satisfied
namespace {
struct left_class : base_class
{
};
struct right_class : base_class
{
};
struct ambiguous_derived_class : left_class, right_class
{
};
}  // namespace

template <>
struct nativepg::row_traits<ambiguous_derived_class>
{
    static constexpr auto members = std::tuple{member_descriptor<&base_class::a>("a")};
};
static_assert(!row_type<ambiguous_derived_class>);

// If the pointer-to-member points to an unrelated class, the concept is not satisfied
namespace {
struct foreign_descriptor_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<foreign_descriptor_row>
{
    static constexpr auto members = std::tuple{member_descriptor<&base_class::a>("a")};
};
static_assert(!row_type<foreign_descriptor_row>);

// If 'members' does not have the right shape, the concept is not satisfied
namespace {
struct no_members_row
{
};
}  // namespace

template <>
struct nativepg::row_traits<no_members_row>
{
    [[maybe_unused]] static constexpr std::int32_t other = 0;
};
static_assert(!row_type<no_members_row>);

// members is a non-static data member
namespace {
struct nonstatic_members_row
{
    int i;
};
}  // namespace

template <>
struct nativepg::row_traits<nonstatic_members_row>
{
    std::tuple<member_descriptor<&nonstatic_members_row::i>> members;
};
static_assert(!row_type<nonstatic_members_row>);

// members is not a tuple
namespace {
struct non_tuple_members_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<non_tuple_members_row>
{
    static constexpr std::int32_t members = 0;
};
static_assert(!row_type<non_tuple_members_row>);

// 'members' is a tuple, but not of member descriptors
namespace {
struct non_descriptor_members_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<non_descriptor_members_row>
{
    static constexpr std::tuple<std::int32_t, double> members{};
};
static_assert(!row_type<non_descriptor_members_row>);

// Only some of the tuple elements are member descriptors
namespace {
struct mixed_members_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<mixed_members_row>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&mixed_members_row::i>("i"),
        42,
    };
};
static_assert(!row_type<mixed_members_row>);

// Two descriptors declaring the same field name
namespace {
struct duplicate_names_row
{
    std::int32_t i;
    std::int32_t j;
};
}  // namespace

template <>
struct nativepg::row_traits<duplicate_names_row>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&duplicate_names_row::i>("f"),
        member_descriptor<&duplicate_names_row::j>("f"),
    };
};
static_assert(!row_type<duplicate_names_row>);

// The duplicates need not be adjacent
namespace {
struct distant_duplicate_names_row
{
    std::int32_t i;
    std::int32_t j;
    std::int32_t k;
};
}  // namespace

template <>
struct nativepg::row_traits<distant_duplicate_names_row>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&distant_duplicate_names_row::i>("f1"),
        member_descriptor<&distant_duplicate_names_row::j>("f2"),
        member_descriptor<&distant_duplicate_names_row::k>("f1"),
    };
};
static_assert(!row_type<distant_duplicate_names_row>);

// Names that only differ in case are distinct, since Postgres quoted
// identifiers are case-sensitive
namespace {
struct case_sensitive_names_row
{
    std::int32_t i;
    std::int32_t j;
};
}  // namespace

template <>
struct nativepg::row_traits<case_sensitive_names_row>
{
    static constexpr auto members = std::tuple{
        member_descriptor<&case_sensitive_names_row::i>("f"),
        member_descriptor<&case_sensitive_names_row::j>("F"),
    };
};
static_assert(row_type<case_sensitive_names_row>);

int main() {}
