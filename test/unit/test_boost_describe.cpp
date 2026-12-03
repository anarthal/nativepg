//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/core/lightweight_test.hpp>
#include <boost/describe/class.hpp>
#include <boost/mp11/tuple.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>

#include "nativepg/row_traits.hpp"
#include "test_utils/test_range_eq.hpp"

using namespace nativepg;
using namespace nativepg::test;
using namespace std::string_view_literals;

namespace {

//
// Helpers to inspect the generated row_traits
//

template <class T>
using members_t = std::remove_cv_t<decltype(row_traits<T>::members)>;

template <class T>
inline constexpr std::size_t num_members_v = std::tuple_size_v<members_t<T>>;

// The pointer to member held by the I-th descriptor
template <class T, std::size_t I>
inline constexpr auto member_at = std::tuple_element_t<I, members_t<T>>::member;

// The type of the above, without the const that the static constexpr member adds
template <class T, std::size_t I>
using member_pointer_t = std::remove_cv_t<decltype(member_at<T, I>)>;

// The names declared by the descriptors, in order
template <class T>
constexpr auto member_names()
{
    return boost::mp11::tuple_apply(
        [](const auto&... descriptors) {
            return std::array<std::string_view, sizeof...(descriptors)>{descriptors.name...};
        },
        row_traits<T>::members
    );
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
static_assert(num_members_v<normal_row> == 3u);
static_assert(member_at<normal_row, 0> == &normal_row::i);
static_assert(member_at<normal_row, 1> == &normal_row::s);
static_assert(member_at<normal_row, 2> == &normal_row::d);

void test_normal_type()
{
    test_range_eq(member_names<normal_row>(), std::array{"i"sv, "s"sv, "d"sv});

    // Sanity check: the pointers can be applied to a row object
    normal_row row{};
    row.*member_at<normal_row, 0> = 42;
    BOOST_TEST_EQ(row.i, 42);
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
static_assert(num_members_v<base_row> == 1u);
static_assert(member_at<base_row, 0> == &base_row::base_i);

struct derived_row : base_row
{
    std::string derived_s;
};
BOOST_DESCRIBE_STRUCT(derived_row, (base_row), (derived_s))

static_assert(row_type<derived_row>);
static_assert(num_members_v<derived_row> == 2u);
static_assert(member_at<derived_row, 0> == &base_row::base_i);
static_assert(member_at<derived_row, 1> == &derived_row::derived_s);

// This is the point of the test: the inherited member yields a
// std::int32_t base_row::*, not a std::int32_t derived_row::*
static_assert(std::is_same_v<member_pointer_t<derived_row, 0>, std::int32_t base_row::*>);
static_assert(std::is_same_v<member_pointer_t<derived_row, 1>, std::string derived_row::*>);

void test_base_class()
{
    test_range_eq(member_names<base_row>(), std::array{"base_i"sv});
    test_range_eq(member_names<derived_row>(), std::array{"base_i"sv, "derived_s"sv});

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
static_assert(num_members_v<grandchild_row> == 3u);
static_assert(member_at<grandchild_row, 0> == &base_row::base_i);
static_assert(member_at<grandchild_row, 1> == &derived_row::derived_s);
static_assert(member_at<grandchild_row, 2> == &grandchild_row::gc_d);

static_assert(std::is_same_v<member_pointer_t<grandchild_row, 0>, std::int32_t base_row::*>);
static_assert(std::is_same_v<member_pointer_t<grandchild_row, 1>, std::string derived_row::*>);
static_assert(std::is_same_v<member_pointer_t<grandchild_row, 2>, double grandchild_row::*>);

void test_two_inheritance_levels()
{
    test_range_eq(member_names<grandchild_row>(), std::array{"base_i"sv, "derived_s"sv, "gc_d"sv});

    grandchild_row row{};
    row.*member_at<grandchild_row, 1> = "abc";
    BOOST_TEST_EQ(row.derived_s, "abc");
}

//
// A type with no members yields an empty member tuple
//

struct empty_row
{
};
BOOST_DESCRIBE_STRUCT(empty_row, (), ())

static_assert(row_type<empty_row>);
static_assert(num_members_v<empty_row> == 0u);
static_assert(std::is_same_v<members_t<empty_row>, std::tuple<>>);

//
// Types that are not aggregates are supported. Unlike Boost.Pfr,
// Boost.Describe handles these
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
static_assert(num_members_v<non_aggregate_row> == 2u);
static_assert(member_at<non_aggregate_row, 0> == &non_aggregate_row::i);
static_assert(member_at<non_aggregate_row, 1> == &non_aggregate_row::s);

void test_non_aggregate_type()
{
    test_range_eq(member_names<non_aggregate_row>(), std::array{"i"sv, "s"sv});

    non_aggregate_row row{42};
    BOOST_TEST_EQ((row.*member_at<non_aggregate_row, 0>), 42);
}

//
// Member functions and static data members may be described,
// but must not become row fields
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
static_assert(num_members_v<member_function_row> == 2u);
static_assert(member_at<member_function_row, 0> == &member_function_row::i);
static_assert(member_at<member_function_row, 1> == &member_function_row::s);

void test_member_functions_excluded()
{
    test_range_eq(member_names<member_function_row>(), std::array{"i"sv, "s"sv});
}

//
// Only public members become row fields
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
static_assert(num_members_v<access_row> == 2u);
static_assert(member_at<access_row, 0> == &access_row::public_i);
static_assert(member_at<access_row, 1> == &access_row::public_s);

void test_non_public_members_excluded()
{
    test_range_eq(member_names<access_row>(), std::array{"public_i"sv, "public_s"sv});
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
