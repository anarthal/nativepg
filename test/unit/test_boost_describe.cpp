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
#include <string_view>
#include <tuple>
#include <type_traits>

#include "nativepg/row_traits.hpp"

using namespace nativepg;
using namespace std::string_view_literals;

namespace nativepg {

std::ostream& operator<<(std::ostream& os, const by_name_options& v)
{
    return os << "{ .name=" << v.name << " }";
}

}  // namespace nativepg

namespace {

//
// Helpers to inspect the generated row_traits
//

template <class T>
using mappings_t = std::remove_cv_t<decltype(row_traits<T>::mappings)>;

template <class T>
inline constexpr std::size_t num_mappings_v = std::tuple_size_v<mappings_t<T>>;

// The pointer to member held by the I-th mapping's accessor
template <class T, std::size_t I>
inline constexpr auto member_at = std::tuple_element_t<I, mappings_t<T>>::accessor_type::pointer;

// The type of the above, without the const that the static constexpr member adds
template <class T, std::size_t I>
using member_pointer_t = std::remove_cv_t<decltype(member_at<T, I>)>;

// The name declared by the I-th mapping
template <class T, std::size_t I>
constexpr std::string_view member_name_at()
{
    return std::get<I>(row_traits<T>::mappings).name_options.name;
}

// The I-th mapping
template <class T, std::size_t I>
constexpr auto& mapping_at()
{
    return std::get<I>(row_traits<T>::mappings);
}

//
// A plain struct: one descriptor per member, in declaration order
//

struct normal_row
{
    std::int32_t i;
    std::string s;
    double d;
};
BOOST_DESCRIBE_STRUCT(normal_row, (), (i, s, d))

static_assert(row_type<normal_row>);
static_assert(num_mappings_v<normal_row> == 3u);
static_assert(member_at<normal_row, 0> == &normal_row::i);
static_assert(member_at<normal_row, 1> == &normal_row::s);
static_assert(member_at<normal_row, 2> == &normal_row::d);

void test_normal_type()
{
    normal_row row{};

    // Accessors
    BOOST_TEST_EQ(&(mapping_at<normal_row, 0>()).accessor(row), &row.i);
    BOOST_TEST_EQ(&(mapping_at<normal_row, 1>()).accessor(row), &row.s);
    BOOST_TEST_EQ(&(mapping_at<normal_row, 2>()).accessor(row), &row.d);

    // Names
    BOOST_TEST_EQ((mapping_at<normal_row, 0>().name_options), by_name_options{"i"});
    BOOST_TEST_EQ((member_name_at<normal_row, 1>()), "s"sv);
    BOOST_TEST_EQ((member_name_at<normal_row, 2>()), "d"sv);
}

//
// A struct that inherits its first member. Inherited members come first,
// and their pointers are declared by the base class rather than by the row type
//

struct base_row
{
    std::int32_t base_i;
};
BOOST_DESCRIBE_STRUCT(base_row, (), (base_i))

static_assert(row_type<base_row>);
static_assert(num_mappings_v<base_row> == 1u);
static_assert(member_at<base_row, 0> == &base_row::base_i);

struct derived_row : base_row
{
    std::string derived_s;
};
BOOST_DESCRIBE_STRUCT(derived_row, (base_row), (derived_s))

static_assert(row_type<derived_row>);
static_assert(num_mappings_v<derived_row> == 2u);
static_assert(member_at<derived_row, 0> == &base_row::base_i);
static_assert(member_at<derived_row, 1> == &derived_row::derived_s);

// The inherited member yields a std::int32_t base_row::*, not a std::int32_t derived_row::*
static_assert(std::is_same_v<member_pointer_t<derived_row, 0>, std::int32_t base_row::*>);
static_assert(std::is_same_v<member_pointer_t<derived_row, 1>, std::string derived_row::*>);

void test_base_class()
{
    BOOST_TEST_EQ((member_name_at<base_row, 0>()), "base_i"sv);
    BOOST_TEST_EQ((member_name_at<derived_row, 0>()), "base_i"sv);
    BOOST_TEST_EQ((member_name_at<derived_row, 1>()), "derived_s"sv);

    // A pointer declared by the base class can still be applied to a derived object
    derived_row row{};
    row.*member_at<derived_row, 0> = 42;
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
static_assert(num_mappings_v<grandchild_row> == 3u);
static_assert(member_at<grandchild_row, 0> == &base_row::base_i);
static_assert(member_at<grandchild_row, 1> == &derived_row::derived_s);
static_assert(member_at<grandchild_row, 2> == &grandchild_row::gc_d);

static_assert(std::is_same_v<member_pointer_t<grandchild_row, 0>, std::int32_t base_row::*>);
static_assert(std::is_same_v<member_pointer_t<grandchild_row, 1>, std::string derived_row::*>);
static_assert(std::is_same_v<member_pointer_t<grandchild_row, 2>, double grandchild_row::*>);

void test_two_inheritance_levels()
{
    BOOST_TEST_EQ((member_name_at<grandchild_row, 0>()), "base_i"sv);
    BOOST_TEST_EQ((member_name_at<grandchild_row, 1>()), "derived_s"sv);
    BOOST_TEST_EQ((member_name_at<grandchild_row, 2>()), "gc_d"sv);

    grandchild_row row{};
    row.*member_at<grandchild_row, 1> = "abc";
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
static_assert(num_mappings_v<empty_row> == 0u);
static_assert(std::is_same_v<mappings_t<empty_row>, std::tuple<>>);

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
static_assert(num_mappings_v<non_aggregate_row> == 2u);
static_assert(member_at<non_aggregate_row, 0> == &non_aggregate_row::i);
static_assert(member_at<non_aggregate_row, 1> == &non_aggregate_row::s);

void test_non_aggregate_type()
{
    BOOST_TEST_EQ((member_name_at<non_aggregate_row, 0>()), "i"sv);
    BOOST_TEST_EQ((member_name_at<non_aggregate_row, 1>()), "s"sv);

    non_aggregate_row row{42};
    BOOST_TEST_EQ((row.*member_at<non_aggregate_row, 0>), 42);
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
static_assert(num_mappings_v<member_function_row> == 2u);
static_assert(member_at<member_function_row, 0> == &member_function_row::i);
static_assert(member_at<member_function_row, 1> == &member_function_row::s);

void test_member_functions_excluded()
{
    BOOST_TEST_EQ((member_name_at<member_function_row, 0>()), "i"sv);
    BOOST_TEST_EQ((member_name_at<member_function_row, 1>()), "s"sv);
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
static_assert(num_mappings_v<access_row> == 2u);
static_assert(member_at<access_row, 0> == &access_row::public_i);
static_assert(member_at<access_row, 1> == &access_row::public_s);

void test_non_public_members_excluded()
{
    BOOST_TEST_EQ((member_name_at<access_row, 0>()), "public_i"sv);
    BOOST_TEST_EQ((member_name_at<access_row, 1>()), "public_s"sv);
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
