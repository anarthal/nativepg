//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/core/lightweight_test.hpp>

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
// A tuple with several elements: one mapping per element, in declaration order,
// matched by position
//

using normal_row = std::tuple<std::int32_t, std::string, double>;

static_assert(row_type<normal_row>);
static_assert(row_traits<normal_row>::map_by == mapping_mode::by_position);
static_assert(num_mappings_v<normal_row> == 3u);
static_assert(std::is_same_v<mapped_type_t<normal_row, 0>, std::int32_t>);
static_assert(std::is_same_v<mapped_type_t<normal_row, 1>, std::string>);
static_assert(std::is_same_v<mapped_type_t<normal_row, 2>, double>);

void test_normal_type()
{
    normal_row row{};

    // Accessors
    BOOST_TEST_EQ(&(mapping_at<normal_row, 0>()).accessor(row), &std::get<0>(row));
    BOOST_TEST_EQ(&(mapping_at<normal_row, 1>()).accessor(row), &std::get<1>(row));
    BOOST_TEST_EQ(&(mapping_at<normal_row, 2>()).accessor(row), &std::get<2>(row));

    // Since we're matching by position, no name is attached to the mappings
    BOOST_TEST_EQ((mapping_at<normal_row, 0>().name_options), by_name_options{});
    BOOST_TEST_EQ((mapping_at<normal_row, 1>().name_options), by_name_options{});
    BOOST_TEST_EQ((mapping_at<normal_row, 2>().name_options), by_name_options{});

    // The reference the accessor yields can be written through
    mapping_at<normal_row, 1>().accessor(row) = "abc";
    BOOST_TEST_EQ(std::get<1>(row), "abc");
}

//
// A tuple with a single element
//

using single_row = std::tuple<std::int64_t>;

static_assert(row_type<single_row>);
static_assert(row_traits<single_row>::map_by == mapping_mode::by_position);
static_assert(num_mappings_v<single_row> == 1u);
static_assert(std::is_same_v<mapped_type_t<single_row, 0>, std::int64_t>);

void test_single_element()
{
    single_row row{};

    BOOST_TEST_EQ(&(mapping_at<single_row, 0>()).accessor(row), &std::get<0>(row));
    BOOST_TEST_EQ((mapping_at<single_row, 0>().name_options), by_name_options{});

    mapping_at<single_row, 0>().accessor(row) = 42;
    BOOST_TEST_EQ(std::get<0>(row), 42);
}

//
// An empty tuple yields an empty mapping tuple
//

using empty_row = std::tuple<>;

static_assert(row_type<empty_row>);
static_assert(row_traits<empty_row>::map_by == mapping_mode::by_position);
static_assert(num_mappings_v<empty_row> == 0u);

//
// Repeated element types are fine: matching is by position, so there are
// no names that could collide
//

using repeated_row = std::tuple<std::int32_t, std::int32_t>;

static_assert(row_type<repeated_row>);
static_assert(num_mappings_v<repeated_row> == 2u);
static_assert(std::is_same_v<mapped_type_t<repeated_row, 0>, std::int32_t>);
static_assert(std::is_same_v<mapped_type_t<repeated_row, 1>, std::int32_t>);

void test_repeated_types()
{
    repeated_row row{};

    // Each mapping addresses a distinct element
    BOOST_TEST_EQ(&(mapping_at<repeated_row, 0>()).accessor(row), &std::get<0>(row));
    BOOST_TEST_EQ(&(mapping_at<repeated_row, 1>()).accessor(row), &std::get<1>(row));
    BOOST_TEST_NE(
        static_cast<const void*>(&(mapping_at<repeated_row, 0>()).accessor(row)),
        static_cast<const void*>(&(mapping_at<repeated_row, 1>()).accessor(row))
    );
}

//
// Nested tuples are mapped as a single field (the element type is the inner tuple)
//

using nested_row = std::tuple<std::tuple<std::int32_t>, std::string>;

static_assert(row_type<nested_row>);
static_assert(num_mappings_v<nested_row> == 2u);
static_assert(std::is_same_v<mapped_type_t<nested_row, 0>, std::tuple<std::int32_t>>);
static_assert(std::is_same_v<mapped_type_t<nested_row, 1>, std::string>);

//
// Tuples with const elements are rejected: we can't write the parsed value into them
//

static_assert(!row_type<std::tuple<const std::int32_t>>);
static_assert(!row_type<std::tuple<std::int32_t, const std::string>>);

//
// The tuple specialization must not claim types that aren't std::tuple
//

static_assert(!row_type<std::pair<std::int32_t, std::string>>);

struct not_a_tuple_row
{
    std::int32_t i;
    std::string s;
};

static_assert(!row_type<not_a_tuple_row>);

}  // namespace

int main()
{
    test_normal_type();
    test_single_element();
    test_repeated_types();

    return boost::report_errors();
}
