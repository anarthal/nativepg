//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/core/lightweight_test.hpp>
#include <boost/describe/class.hpp>

#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>

#include "nativepg/row_traits.hpp"

using namespace nativepg;

namespace nativepg {

std::ostream& operator<<(std::ostream& os, const by_name_options& v)
{
    return os << "{ .name=" << v.name << " }";
}

}  // namespace nativepg

namespace {

//
// Helpers to inspect the generated row_traits.
//

template <class T>
inline constexpr std::size_t
    num_mappings_v = std::tuple_size_v<std::remove_cv_t<decltype(row_traits<T>::mappings)>>;

// The I-th mapping
template <class T, std::size_t I>
constexpr auto& mapping_at()
{
    return std::get<I>(row_traits<T>::mappings);
}

// The C++ type that the I-th mapping maps its field to
template <class T, std::size_t I>
using mapped_type_t = std::remove_reference_t<decltype(mapping_at<T, I>().accessor(std::declval<T&>()))>;

//
// A plain struct: one mapping per member, in declaration order
//

struct normal_row
{
    std::int32_t i;
    std::string s;
    double d;
};
BOOST_DESCRIBE_STRUCT(normal_row, (), (i, s, d))

static_assert(row_type<normal_row>);
static_assert(row_traits<normal_row>::map_by == mapping_mode::by_name);
static_assert(num_mappings_v<normal_row> == 3u);
static_assert(std::is_same_v<mapped_type_t<normal_row, 0>, std::int32_t>);
static_assert(std::is_same_v<mapped_type_t<normal_row, 1>, std::string>);
static_assert(std::is_same_v<mapped_type_t<normal_row, 2>, double>);

void test_normal_type()
{
    normal_row row{};

    // Accessors
    BOOST_TEST_EQ(&(mapping_at<normal_row, 0>()).accessor(row), &row.i);
    BOOST_TEST_EQ(&(mapping_at<normal_row, 1>()).accessor(row), &row.s);
    BOOST_TEST_EQ(&(mapping_at<normal_row, 2>()).accessor(row), &row.d);

    // Names
    BOOST_TEST_EQ((mapping_at<normal_row, 0>().name_options), by_name_options{"i"});
    BOOST_TEST_EQ((mapping_at<normal_row, 1>().name_options), by_name_options{"s"});
    BOOST_TEST_EQ((mapping_at<normal_row, 2>().name_options), by_name_options{"d"});
}

//
// A struct that inherits its first member. Inherited members come first,
// and their mappings apply to a derived object just like any other
//

struct base_row
{
    std::int32_t base_i;
};
BOOST_DESCRIBE_STRUCT(base_row, (), (base_i))

static_assert(row_type<base_row>);
static_assert(row_traits<base_row>::map_by == mapping_mode::by_name);
static_assert(num_mappings_v<base_row> == 1u);
static_assert(std::is_same_v<mapped_type_t<base_row, 0>, std::int32_t>);

struct derived_row : base_row
{
    std::string derived_s;
};
BOOST_DESCRIBE_STRUCT(derived_row, (base_row), (derived_s))

static_assert(row_type<derived_row>);
static_assert(row_traits<derived_row>::map_by == mapping_mode::by_name);
static_assert(num_mappings_v<derived_row> == 2u);
static_assert(std::is_same_v<mapped_type_t<derived_row, 0>, std::int32_t>);
static_assert(std::is_same_v<mapped_type_t<derived_row, 1>, std::string>);

void test_base_class()
{
    base_row brow{};

    BOOST_TEST_EQ(&(mapping_at<base_row, 0>()).accessor(brow), &brow.base_i);
    BOOST_TEST_EQ((mapping_at<base_row, 0>().name_options), by_name_options{"base_i"});

    derived_row row{};

    // Accessors, inherited member first
    BOOST_TEST_EQ(&(mapping_at<derived_row, 0>()).accessor(row), &row.base_i);
    BOOST_TEST_EQ(&(mapping_at<derived_row, 1>()).accessor(row), &row.derived_s);

    // Names
    BOOST_TEST_EQ((mapping_at<derived_row, 0>().name_options), by_name_options{"base_i"});
    BOOST_TEST_EQ((mapping_at<derived_row, 1>().name_options), by_name_options{"derived_s"});

    // The reference the accessor yields can be written through
    mapping_at<derived_row, 0>().accessor(row) = 42;
    BOOST_TEST_EQ(row.base_i, 42);
}

//
// With several levels, members are listed from the least to the most derived
//

struct grandchild_row : derived_row
{
    double gc_d;
};
BOOST_DESCRIBE_STRUCT(grandchild_row, (derived_row), (gc_d))

static_assert(row_type<grandchild_row>);
static_assert(row_traits<grandchild_row>::map_by == mapping_mode::by_name);
static_assert(num_mappings_v<grandchild_row> == 3u);
static_assert(std::is_same_v<mapped_type_t<grandchild_row, 0>, std::int32_t>);
static_assert(std::is_same_v<mapped_type_t<grandchild_row, 1>, std::string>);
static_assert(std::is_same_v<mapped_type_t<grandchild_row, 2>, double>);

void test_two_inheritance_levels()
{
    grandchild_row row{};

    // Accessors
    BOOST_TEST_EQ(&(mapping_at<grandchild_row, 0>()).accessor(row), &row.base_i);
    BOOST_TEST_EQ(&(mapping_at<grandchild_row, 1>()).accessor(row), &row.derived_s);
    BOOST_TEST_EQ(&(mapping_at<grandchild_row, 2>()).accessor(row), &row.gc_d);

    // Names
    BOOST_TEST_EQ((mapping_at<grandchild_row, 0>().name_options), by_name_options{"base_i"});
    BOOST_TEST_EQ((mapping_at<grandchild_row, 1>().name_options), by_name_options{"derived_s"});
    BOOST_TEST_EQ((mapping_at<grandchild_row, 2>().name_options), by_name_options{"gc_d"});

    mapping_at<grandchild_row, 1>().accessor(row) = "abc";
    BOOST_TEST_EQ(row.derived_s, "abc");
}

//
// A type with no members yields an empty mapping tuple
//

struct empty_row
{
};
BOOST_DESCRIBE_STRUCT(empty_row, (), ())

static_assert(row_type<empty_row>);
static_assert(row_traits<empty_row>::map_by == mapping_mode::by_name);
static_assert(num_mappings_v<empty_row> == 0u);

//
// Types that are not aggregates are supported
//

struct non_aggregate_row
{
    non_aggregate_row() = default;
    explicit non_aggregate_row(std::int32_t v) : i(v) {}

    std::int32_t i{};
    std::string s;
};
BOOST_DESCRIBE_STRUCT(non_aggregate_row, (), (i, s))

static_assert(!std::is_aggregate_v<non_aggregate_row>);
static_assert(row_type<non_aggregate_row>);
static_assert(row_traits<non_aggregate_row>::map_by == mapping_mode::by_name);
static_assert(num_mappings_v<non_aggregate_row> == 2u);
static_assert(std::is_same_v<mapped_type_t<non_aggregate_row, 0>, std::int32_t>);
static_assert(std::is_same_v<mapped_type_t<non_aggregate_row, 1>, std::string>);

void test_non_aggregate_type()
{
    non_aggregate_row row{42};

    // Accessors
    BOOST_TEST_EQ(&(mapping_at<non_aggregate_row, 0>()).accessor(row), &row.i);
    BOOST_TEST_EQ(&(mapping_at<non_aggregate_row, 1>()).accessor(row), &row.s);
    BOOST_TEST_EQ((mapping_at<non_aggregate_row, 0>().accessor(row)), 42);

    // Names
    BOOST_TEST_EQ((mapping_at<non_aggregate_row, 0>().name_options), by_name_options{"i"});
    BOOST_TEST_EQ((mapping_at<non_aggregate_row, 1>().name_options), by_name_options{"s"});
}

//
// We don't ask for member functions or static data members
//

struct member_function_row
{
    std::int32_t i;
    std::string s;

    static constexpr std::int32_t static_field = 42;

    std::int32_t get_i() const { return i; }
    static std::int32_t make() { return 0; }
};
BOOST_DESCRIBE_STRUCT(member_function_row, (), (i, s, static_field, get_i, make))

static_assert(row_type<member_function_row>);
static_assert(row_traits<member_function_row>::map_by == mapping_mode::by_name);
static_assert(num_mappings_v<member_function_row> == 2u);
static_assert(std::is_same_v<mapped_type_t<member_function_row, 0>, std::int32_t>);
static_assert(std::is_same_v<mapped_type_t<member_function_row, 1>, std::string>);

void test_member_functions_excluded()
{
    member_function_row row{};

    // Accessors: only the two non-static data members are mapped
    BOOST_TEST_EQ(&(mapping_at<member_function_row, 0>()).accessor(row), &row.i);
    BOOST_TEST_EQ(&(mapping_at<member_function_row, 1>()).accessor(row), &row.s);

    // Names
    BOOST_TEST_EQ((mapping_at<member_function_row, 0>().name_options), by_name_options{"i"});
    BOOST_TEST_EQ((mapping_at<member_function_row, 1>().name_options), by_name_options{"s"});
}

//
// We only ask for public members
//

class access_row
{
    std::int32_t private_i_{};

protected:
    std::int32_t protected_i_{};

public:
    std::int32_t public_i{};
    std::string public_s;

    BOOST_DESCRIBE_CLASS(access_row, (), (public_i, public_s), (protected_i_), (private_i_))
};

static_assert(row_type<access_row>);
static_assert(row_traits<access_row>::map_by == mapping_mode::by_name);
static_assert(num_mappings_v<access_row> == 2u);
static_assert(std::is_same_v<mapped_type_t<access_row, 0>, std::int32_t>);
static_assert(std::is_same_v<mapped_type_t<access_row, 1>, std::string>);

void test_non_public_members_excluded()
{
    access_row row{};

    // Accessors: only the two public data members are mapped
    BOOST_TEST_EQ(&(mapping_at<access_row, 0>()).accessor(row), &row.public_i);
    BOOST_TEST_EQ(&(mapping_at<access_row, 1>()).accessor(row), &row.public_s);

    // Names
    BOOST_TEST_EQ((mapping_at<access_row, 0>().name_options), by_name_options{"public_i"});
    BOOST_TEST_EQ((mapping_at<access_row, 1>().name_options), by_name_options{"public_s"});
}

//
// The Boost.Describe specialization must not claim types that aren't described
//

struct not_described_row
{
    std::int32_t i;
};

static_assert(!row_type<not_described_row>);

}  // namespace

int main()
{
    test_normal_type();
    test_base_class();
    test_two_inheritance_levels();
    test_non_aggregate_type();
    test_member_functions_excluded();
    test_non_public_members_excluded();

    return boost::report_errors();
}
