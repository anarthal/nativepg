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

template <class T, std::size_t I>
using descriptor_at = std::tuple_element_t<I, members_t<T>>;

// The type of the pointer-to-member held by the I-th descriptor, without
// the const that the static constexpr member adds
template <class T, std::size_t I>
using member_pointer_at = std::remove_cv_t<decltype(descriptor_at<T, I>::member)>;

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
// Types used by the tests
//

// A plain struct with members of several types
struct normal_row
{
    std::int32_t i;
    std::string s;
    double d;
};
BOOST_DESCRIBE_STRUCT(normal_row, (), (i, s, d))

// A struct that inherits its first member
struct base_row
{
    std::int32_t base_i;
};
BOOST_DESCRIBE_STRUCT(base_row, (), (base_i))

struct derived_row : base_row
{
    std::string derived_s;
};
BOOST_DESCRIBE_STRUCT(derived_row, (base_row), (derived_s))

// Two levels of inheritance, to pin down ordering
struct grandchild_row : derived_row
{
    double gc_d;
};
BOOST_DESCRIBE_STRUCT(grandchild_row, (derived_row), (gc_d))

// A struct with no members at all
struct empty_row
{
};
BOOST_DESCRIBE_STRUCT(empty_row, (), ())

// Not an aggregate: it has user-provided constructors. Unlike Boost.Pfr,
// Boost.Describe handles these
struct non_aggregate_row
{
    non_aggregate_row() = default;
    explicit non_aggregate_row(std::int32_t v) : i(v) {}

    std::int32_t i{};
    std::string s;
};
BOOST_DESCRIBE_STRUCT(non_aggregate_row, (), (i, s))

// Member functions and static data members are described, but must not
// become row fields
struct member_function_row
{
    std::int32_t i;
    std::string s;

    static constexpr std::int32_t static_field = 42;

    std::int32_t get_i() const { return i; }
    static std::int32_t make() { return 0; }
};
BOOST_DESCRIBE_STRUCT(member_function_row, (), (i, s, static_field, get_i, make))

// Only public members become row fields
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

// The Boost.Describe specialization must not claim types that aren't described
struct not_described_row
{
    std::int32_t i;
};

//
// All of the described types above are valid row types
//
static_assert(row_type<normal_row>);
static_assert(row_type<base_row>);
static_assert(row_type<derived_row>);
static_assert(row_type<grandchild_row>);
static_assert(row_type<empty_row>);
static_assert(row_type<non_aggregate_row>);
static_assert(row_type<member_function_row>);
static_assert(row_type<access_row>);

static_assert(!row_type<not_described_row>);

//
// Tests
//

// A plain struct: one descriptor per member, in declaration order
void test_normal_type()
{
    static_assert(num_members_v<normal_row> == 3u);
    test_range_eq(member_names<normal_row>(), std::array{"i"sv, "s"sv, "d"sv});

    // Member types are taken from the pointers
    static_assert(std::is_same_v<descriptor_at<normal_row, 0>::type, std::int32_t>);
    static_assert(std::is_same_v<descriptor_at<normal_row, 1>::type, std::string>);
    static_assert(std::is_same_v<descriptor_at<normal_row, 2>::type, double>);

    // The pointers address the right members
    static_assert(descriptor_at<normal_row, 0>::member == &normal_row::i);
    static_assert(descriptor_at<normal_row, 1>::member == &normal_row::s);
    static_assert(descriptor_at<normal_row, 2>::member == &normal_row::d);

    // Sanity check: the pointers can be applied to a row object
    normal_row row{};
    row.*(descriptor_at<normal_row, 0>::member) = 42;
    BOOST_TEST_EQ(row.i, 42);
}

// Inherited members come first, and their pointers are declared
// by the base class rather than by the row type
void test_base_class()
{
    static_assert(num_members_v<derived_row> == 2u);
    test_range_eq(member_names<derived_row>(), std::array{"base_i"sv, "derived_s"sv});

    static_assert(std::is_same_v<descriptor_at<derived_row, 0>::type, std::int32_t>);
    static_assert(std::is_same_v<descriptor_at<derived_row, 1>::type, std::string>);

    // This is the point of the test: the inherited member yields a
    // std::int32_t base_row::*, not a std::int32_t derived_row::*
    static_assert(std::is_same_v<member_pointer_at<derived_row, 0>, std::int32_t base_row::*>);
    static_assert(std::is_same_v<member_pointer_at<derived_row, 1>, std::string derived_row::*>);
    static_assert(descriptor_at<derived_row, 0>::member == &base_row::base_i);

    // Such a pointer can still be applied to an object of the row type
    derived_row row{};
    row.*(descriptor_at<derived_row, 0>::member) = 42;
    BOOST_TEST_EQ(row.base_i, 42);

    // The base class is a valid row type on its own
    static_assert(num_members_v<base_row> == 1u);
    test_range_eq(member_names<base_row>(), std::array{"base_i"sv});
}

// With several levels, members are listed from the least to the most derived
void test_two_inheritance_levels()
{
    static_assert(num_members_v<grandchild_row> == 3u);
    test_range_eq(member_names<grandchild_row>(), std::array{"base_i"sv, "derived_s"sv, "gc_d"sv});

    static_assert(std::is_same_v<member_pointer_at<grandchild_row, 0>, std::int32_t base_row::*>);
    static_assert(std::is_same_v<member_pointer_at<grandchild_row, 1>, std::string derived_row::*>);
    static_assert(std::is_same_v<member_pointer_at<grandchild_row, 2>, double grandchild_row::*>);

    grandchild_row row{};
    row.*(descriptor_at<grandchild_row, 1>::member) = "abc";
    BOOST_TEST_EQ(row.derived_s, "abc");
}

// A type with no members yields an empty member tuple
void test_empty_type()
{
    static_assert(num_members_v<empty_row> == 0u);
    static_assert(std::is_same_v<members_t<empty_row>, std::tuple<>>);
}

// Types that are not aggregates are supported
void test_non_aggregate_type()
{
    static_assert(!std::is_aggregate_v<non_aggregate_row>);

    static_assert(num_members_v<non_aggregate_row> == 2u);
    test_range_eq(member_names<non_aggregate_row>(), std::array{"i"sv, "s"sv});

    static_assert(std::is_same_v<descriptor_at<non_aggregate_row, 0>::type, std::int32_t>);
    static_assert(std::is_same_v<descriptor_at<non_aggregate_row, 1>::type, std::string>);

    non_aggregate_row row{42};
    BOOST_TEST_EQ(row.*(descriptor_at<non_aggregate_row, 0>::member), 42);
}

// Member functions and static data members are skipped
void test_member_functions_excluded()
{
    static_assert(num_members_v<member_function_row> == 2u);
    test_range_eq(member_names<member_function_row>(), std::array{"i"sv, "s"sv});

    static_assert(descriptor_at<member_function_row, 0>::member == &member_function_row::i);
    static_assert(descriptor_at<member_function_row, 1>::member == &member_function_row::s);
}

// Non-public members are skipped
void test_non_public_members_excluded()
{
    static_assert(num_members_v<access_row> == 2u);
    test_range_eq(member_names<access_row>(), std::array{"public_i"sv, "public_s"sv});

    static_assert(descriptor_at<access_row, 0>::member == &access_row::public_i);
    static_assert(descriptor_at<access_row, 1>::member == &access_row::public_s);
}

}  // namespace

int main()
{
    test_normal_type();
    test_base_class();
    test_two_inheritance_levels();
    test_empty_type();
    test_non_aggregate_type();
    test_member_functions_excluded();
    test_non_public_members_excluded();

    return boost::report_errors();
}
