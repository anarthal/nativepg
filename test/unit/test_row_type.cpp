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
// TODO: the tests about inheritance here are covering member(), not row_type.
// For row_type, it is just a 'non-working accessor'.
// They should be split to a separate file. Or removed, IDK if they add much now.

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
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{
        member<&aggregate_row::i>("i"),
        member<&aggregate_row::s>("s"),
    };
};
static_assert(row_type<aggregate_row>);

// A row with no mappings
namespace {
struct empty_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<empty_row>
{
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr std::tuple<> mappings{};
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
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{
        member<&base_class::a>("a"),
        member<&derived_class::b>("b"),
    };
};
static_assert(row_type<derived_class>);

// Malformed: a pointer to a member of a derived class, used for a base row type
template <>
struct nativepg::row_traits<base_class>
{
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{member<&derived_class::b>("b")};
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
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{member<&base_class::a>("a")};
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
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{member<&base_class::a>("a")};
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
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{member<&base_class::a>("a")};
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
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{member<&base_class::a>("a")};
};
static_assert(!row_type<foreign_descriptor_row>);

// If 'mappings' does not have the right shape, the concept is not satisfied
namespace {
struct no_mappings_row
{
};
}  // namespace

template <>
struct nativepg::row_traits<no_mappings_row>
{
    static constexpr auto map_by = mapping_mode::by_name;
    [[maybe_unused]] static constexpr std::int32_t other = 0;
};
static_assert(!row_type<no_mappings_row>);

// mappings is a non-static data member
namespace {
struct nonstatic_mappings_row
{
    int i;
};
}  // namespace

template <>
struct nativepg::row_traits<nonstatic_mappings_row>
{
    static constexpr auto map_by = mapping_mode::by_name;
    std::tuple<field_mapping<member_accessor<&nonstatic_mappings_row::i>>> mappings;
};
static_assert(!row_type<nonstatic_mappings_row>);

// mappings is not a tuple
namespace {
struct non_tuple_mappings_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<non_tuple_mappings_row>
{
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr std::int32_t mappings = 0;
};
static_assert(!row_type<non_tuple_mappings_row>);

// 'mappings' is a tuple, but not of field mappings
namespace {
struct non_mapping_tuple_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<non_mapping_tuple_row>
{
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr std::tuple<std::int32_t, double> mappings{};
};
static_assert(!row_type<non_mapping_tuple_row>);

// Only some of the tuple elements are member descriptors
namespace {
struct mixed_mappings_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<mixed_mappings_row>
{
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{
        member<&mixed_mappings_row::i>("i"),
        42,
    };
};
static_assert(!row_type<mixed_mappings_row>);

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
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{
        member<&duplicate_names_row::i>("f"),
        member<&duplicate_names_row::j>("f"),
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
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{
        member<&distant_duplicate_names_row::i>("f1"),
        member<&distant_duplicate_names_row::j>("f2"),
        member<&distant_duplicate_names_row::k>("f1"),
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
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{
        member<&case_sensitive_names_row::i>("f"),
        member<&case_sensitive_names_row::j>("F"),
    };
};
static_assert(row_type<case_sensitive_names_row>);

//
// Accessors need not be member_accessor: any function object returning a
// non-const lvalue reference to the field, given a row object, works
//

// A hand-written function object
namespace {
struct functor_row
{
    std::int32_t i;
};

struct i_accessor
{
    constexpr std::int32_t& operator()(functor_row& row) const { return row.i; }
};
}  // namespace

template <>
struct nativepg::row_traits<functor_row>
{
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{
        field_mapping<i_accessor>{.accessor = {}, .name_options = {.name = "i"}},
    };
};
static_assert(row_type<functor_row>);

// Lambdas work
namespace {
struct nested_row
{
    std::int32_t value;
};
}  // namespace

template <>
struct nativepg::row_traits<nested_row>
{
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{
        field_mapping{
                      [](nested_row& row) -> auto& { return row.value; },
                      by_name_options{.name = "value"},
                      },
    };
};
static_assert(row_type<nested_row>);

// An accessor returning by value is rejected.
namespace {
struct by_value_accessor_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<by_value_accessor_row>
{
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{
        field_mapping{
                      [](by_value_accessor_row& row) { return row.i; },
                      by_name_options{.name = "i"},
                      },
    };
};
static_assert(!row_type<by_value_accessor_row>);

// An accessor returning a const reference is also rejected
namespace {
struct const_accessor_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<const_accessor_row>
{
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{
        field_mapping{
                      [](const const_accessor_row& row) -> const std::int32_t& { return row.i; },
                      by_name_options{.name = "i"},
                      },
    };
};
static_assert(!row_type<const_accessor_row>);

// An accessor that can't be invoked on a row object is rejected
namespace {
struct unrelated_accessor_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<unrelated_accessor_row>
{
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{
        field_mapping{
                      [](std::string& s) -> auto& { return s; },
                      by_name_options{.name = "i"},
                      },
    };
};
static_assert(!row_type<unrelated_accessor_row>);

// An accessor that can't be invoked at all is rejected
namespace {
struct accessor_non_callable_row
{
    std::int32_t i;
};
struct bad_accessor
{
};
}  // namespace

template <>
struct nativepg::row_traits<accessor_non_callable_row>
{
    static constexpr auto map_by = mapping_mode::by_name;
    static constexpr auto mappings = std::tuple{
        field_mapping<bad_accessor>{{}, by_name_options{.name = "i"}},
    };
};
static_assert(!row_type<accessor_non_callable_row>);

//
// map_by
//

// A specialization without a map_by member is rejected
namespace {
struct no_map_by_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<no_map_by_row>
{
    [[maybe_unused]] static constexpr auto mappings = std::tuple{member<&no_map_by_row::i>("i")};
};
static_assert(!row_type<no_map_by_row>);

// map_by must be convertible to mapping_mode. An int is not, since
// mapping_mode is a scoped enum
namespace {
struct int_map_by_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<int_map_by_row>
{
    static constexpr int map_by = 0;
    [[maybe_unused]] static constexpr auto mappings = std::tuple{member<&int_map_by_row::i>("i")};
};
static_assert(!row_type<int_map_by_row>);

// map_by is a non-static data member
namespace {
struct nonstatic_map_by_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<nonstatic_map_by_row>
{
    mapping_mode map_by;
    [[maybe_unused]] static constexpr auto mappings = std::tuple{member<&nonstatic_map_by_row::i>("i")};
};
static_assert(!row_type<nonstatic_map_by_row>);

//
// Mapping by position
//

// A regular positional row
namespace {
struct positional_row
{
    std::int32_t i;
    std::string s;
};
}  // namespace

template <>
struct nativepg::row_traits<positional_row>
{
    static constexpr auto map_by = mapping_mode::by_position;
    static constexpr auto mappings = std::tuple{
        field_mapping<member_accessor<&positional_row::i>>{},
        field_mapping<member_accessor<&positional_row::s>>{},
    };
};
static_assert(row_type<positional_row>);

// A positional row with no mappings
namespace {
struct empty_positional_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<empty_positional_row>
{
    static constexpr auto map_by = mapping_mode::by_position;
    static constexpr std::tuple<> mappings{};
};
static_assert(row_type<empty_positional_row>);

// Accessors need not be member_accessor here, either
namespace {
struct positional_functor_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<positional_functor_row>
{
    static constexpr auto map_by = mapping_mode::by_position;
    static constexpr auto mappings = std::tuple{
        field_mapping{
                      [](positional_functor_row& row) -> auto& { return row.i; },
                      by_name_options{},
                      },
    };
};
static_assert(row_type<positional_functor_row>);

// Field names are meaningless when mapping by position, so specifying
// them is an error
namespace {
struct positional_named_row
{
    std::int32_t i;
    std::int32_t j;
};
}  // namespace

template <>
struct nativepg::row_traits<positional_named_row>
{
    static constexpr auto map_by = mapping_mode::by_position;
    static constexpr auto mappings = std::tuple{
        member<&positional_named_row::i>("i"),
        member<&positional_named_row::j>("j"),
    };
};
static_assert(!row_type<positional_named_row>);

// It's an error even if only some of the mappings specify a name
namespace {
struct positional_partially_named_row
{
    std::int32_t i;
    std::int32_t j;
};
}  // namespace

template <>
struct nativepg::row_traits<positional_partially_named_row>
{
    static constexpr auto map_by = mapping_mode::by_position;
    static constexpr auto mappings = std::tuple{
        field_mapping<member_accessor<&positional_partially_named_row::i>>{},
        member<&positional_partially_named_row::j>("j"),
    };
};
static_assert(!row_type<positional_partially_named_row>);

// Accessors are checked when mapping by position, too
namespace {
struct positional_by_value_accessor_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<positional_by_value_accessor_row>
{
    static constexpr auto map_by = mapping_mode::by_position;
    static constexpr auto mappings = std::tuple{
        field_mapping{
                      [](positional_by_value_accessor_row& row) { return row.i; },
                      by_name_options{},
                      },
    };
};
static_assert(!row_type<positional_by_value_accessor_row>);

// An accessor that can't be invoked on a row object is rejected, too
namespace {
struct positional_unrelated_accessor_row
{
    std::int32_t i;
};
}  // namespace

template <>
struct nativepg::row_traits<positional_unrelated_accessor_row>
{
    static constexpr auto map_by = mapping_mode::by_position;
    static constexpr auto mappings = std::tuple{
        field_mapping{
                      [](std::string& s) -> auto& { return s; },
                      by_name_options{},
                      },
    };
};
static_assert(!row_type<positional_unrelated_accessor_row>);

int main() {}
