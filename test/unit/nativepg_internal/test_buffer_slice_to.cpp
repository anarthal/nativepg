//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/assert/source_location.hpp>
#include <boost/capy/buffers.hpp>
#include <boost/container/static_vector.hpp>
#include <boost/core/lightweight_test.hpp>

#include <array>
#include <cstddef>
#include <ostream>
#include <ranges>
#include <span>
#include <vector>

#include "nativepg_internal/buffer_slice_to.hpp"
#include "test_utils/test_range_eq.hpp"

using boost::capy::const_buffer;
using nativepg::detail::buffer_slice_to;
using namespace nativepg::test;

namespace {

// Storage that the test buffers point to. Contents are irrelevant,
// since buffer_slice_to() just copies buffer references around
std::array<unsigned char, 256> storage{};

// Creates a buffer pointing to the given position in storage
const_buffer make_buff(std::size_t offset, std::size_t size)
{
    return const_buffer(storage.data() + offset, size);
}

// const_buffer has neither operator== nor operator<<
struct buffer_wrapper
{
    const_buffer b;

    friend bool operator==(const buffer_wrapper& lhs, const buffer_wrapper& rhs)
    {
        return lhs.b.data() == rhs.b.data() && lhs.b.size() == rhs.b.size();
    }
    friend std::ostream& operator<<(std::ostream& os, const buffer_wrapper& v)
    {
        return os << "{ " << v.b.data() << ", " << v.b.size() << " }";
    }
};

constexpr auto as_printable_buffers = std::ranges::views::transform([](const_buffer b) {
    return buffer_wrapper{b};
});

// Invokes buffer_slice_to and checks the appended buffers
bool check_slice(
    std::span<const const_buffer> input,
    std::size_t byte_offset,
    std::size_t byte_length,
    std::span<const const_buffer> expected,
    boost::source_location loc = BOOST_CURRENT_LOCATION
)
{
    std::vector<const_buffer> output;
    buffer_slice_to(input, byte_offset, byte_length, output);
    return test_range_eq(output | as_printable_buffers, expected | as_printable_buffers, loc);
}

// A buffer sequence with sizes 4, 3, 5 (12 bytes in total)
const std::array<const_buffer, 3> input_buffs{
    {make_buff(0u, 4u), make_buff(10u, 3u), make_buff(20u, 5u)}
};

//
// Empty input sequence
//
void test_empty_sequence()
{
    check_slice({}, 0u, 0u, {});
    check_slice({}, 0u, 10u, {});
    check_slice({}, 4u, 10u, {});
}

//
// Single buffer sequences
//
void test_single_buffer_entire()
{
    auto input = std::array<const_buffer, 1>{{make_buff(0u, 8u)}};
    auto expected = std::array<const_buffer, 1>{{make_buff(0u, 8u)}};
    check_slice(input, 0u, 8u, expected);
}

void test_single_buffer_prefix()
{
    auto input = std::array<const_buffer, 1>{{make_buff(0u, 8u)}};
    auto expected = std::array<const_buffer, 1>{{make_buff(0u, 3u)}};
    check_slice(input, 0u, 3u, expected);
}

void test_single_buffer_suffix()
{
    auto input = std::array<const_buffer, 1>{{make_buff(0u, 8u)}};
    auto expected = std::array<const_buffer, 1>{{make_buff(5u, 3u)}};
    check_slice(input, 5u, 3u, expected);
}

void test_single_buffer_middle()
{
    auto input = std::array<const_buffer, 1>{{make_buff(0u, 8u)}};
    auto expected = std::array<const_buffer, 1>{{make_buff(2u, 4u)}};
    check_slice(input, 2u, 4u, expected);
}

//
// Multiple buffers. The cut points may or may not coincide
// with buffer boundaries
//
void test_entire_sequence()
{
    check_slice(input_buffs, 0u, 12u, input_buffs);
}

void test_offset_zero_length_mid_buffer()
{
    auto expected = std::array<const_buffer, 2>{
        {make_buff(0u, 4u), make_buff(10u, 1u)}
    };
    check_slice(input_buffs, 0u, 5u, expected);
}

void test_offset_zero_length_at_boundary()
{
    auto expected = std::array<const_buffer, 2>{
        {make_buff(0u, 4u), make_buff(10u, 3u)}
    };
    check_slice(input_buffs, 0u, 7u, expected);
}

void test_offset_at_boundary()
{
    auto expected = std::array<const_buffer, 2>{
        {make_buff(10u, 3u), make_buff(20u, 5u)}
    };
    check_slice(input_buffs, 4u, 8u, expected);
}

void test_offset_mid_buffer()
{
    auto expected = std::array<const_buffer, 3>{
        {make_buff(2u, 2u), make_buff(10u, 3u), make_buff(20u, 5u)}
    };
    check_slice(input_buffs, 2u, 10u, expected);
}

void test_offset_and_length_mid_buffer()
{
    auto expected = std::array<const_buffer, 3>{
        {make_buff(3u, 1u), make_buff(10u, 3u), make_buff(20u, 2u)}
    };
    check_slice(input_buffs, 3u, 6u, expected);
}

// The slice is contained in a single buffer of the sequence
void test_slice_within_single_buffer()
{
    auto expected = std::array<const_buffer, 1>{{make_buff(11u, 1u)}};
    check_slice(input_buffs, 5u, 1u, expected);
}

// The last buffer in the sequence is not reached
void test_slice_excludes_last_buffer()
{
    auto expected = std::array<const_buffer, 2>{
        {make_buff(1u, 3u), make_buff(10u, 2u)}
    };
    check_slice(input_buffs, 1u, 5u, expected);
}

//
// Clamping
//
void test_zero_length()
{
    check_slice(input_buffs, 0u, 0u, {});
    check_slice(input_buffs, 4u, 0u, {});
    check_slice(input_buffs, 6u, 0u, {});
}

void test_offset_at_end()
{
    check_slice(input_buffs, 12u, 4u, {});
}

void test_offset_past_end()
{
    check_slice(input_buffs, 13u, 4u, {});
    check_slice(input_buffs, 1000u, 1000u, {});
}

void test_length_past_end()
{
    check_slice(input_buffs, 0u, 13u, input_buffs);
    check_slice(input_buffs, 0u, 1000u, input_buffs);

    auto expected = std::array<const_buffer, 2>{
        {make_buff(12u, 1u), make_buff(20u, 5u)}
    };
    check_slice(input_buffs, 6u, 1000u, expected);
}

//
// Zero-sized buffers
//
void test_empty_buffers()
{
    // Sizes 0, 4, 0, 3, 0
    auto input = std::array<const_buffer, 5>{
        {make_buff(0u, 0u), make_buff(0u, 4u), make_buff(10u, 0u), make_buff(20u, 3u), make_buff(30u, 0u)}
    };

    // Leading and trailing empty buffers are skipped, but the ones
    // within the slice are preserved
    auto expected = std::array<const_buffer, 3>{
        {make_buff(0u, 4u), make_buff(10u, 0u), make_buff(20u, 3u)}
    };
    check_slice(input, 0u, 7u, expected);

    // Only the first buffer
    auto expected_first = std::array<const_buffer, 1>{{make_buff(0u, 4u)}};
    check_slice(input, 0u, 4u, expected_first);

    // Only the last buffer
    auto expected_last = std::array<const_buffer, 1>{{make_buff(20u, 3u)}};
    check_slice(input, 4u, 3u, expected_last);

    // All buffers are empty
    auto all_empty = std::array<const_buffer, 2>{
        {make_buff(0u, 0u), make_buff(10u, 0u)}
    };
    check_slice(all_empty, 0u, 10u, {});
}

//
// Output container
//
void test_appends_to_output()
{
    // Pre-existing contents are preserved
    std::vector<const_buffer> output{make_buff(100u, 2u)};
    buffer_slice_to(input_buffs, 4u, 3u, output);

    auto expected = std::array<const_buffer, 2>{
        {make_buff(100u, 2u), make_buff(10u, 3u)}
    };
    test_range_eq(output | as_printable_buffers, expected | as_printable_buffers);
}

void test_other_container_types()
{
    // Any container with push_back(const_buffer) works
    boost::container::static_vector<const_buffer, 8> output;
    buffer_slice_to(input_buffs, 2u, 6u, output);

    auto expected = std::array<const_buffer, 3>{
        {make_buff(2u, 2u), make_buff(10u, 3u), make_buff(20u, 1u)}
    };
    test_range_eq(output | as_printable_buffers, expected | as_printable_buffers);
}

}  // namespace

int main()
{
    test_empty_sequence();
    test_single_buffer_entire();
    test_single_buffer_prefix();
    test_single_buffer_suffix();
    test_single_buffer_middle();
    test_entire_sequence();
    test_offset_zero_length_mid_buffer();
    test_offset_zero_length_at_boundary();
    test_offset_at_boundary();
    test_offset_mid_buffer();
    test_offset_and_length_mid_buffer();
    test_slice_within_single_buffer();
    test_slice_excludes_last_buffer();
    test_zero_length();
    test_offset_at_end();
    test_offset_past_end();
    test_length_past_end();
    test_empty_buffers();
    test_appends_to_output();
    test_other_container_types();

    return boost::report_errors();
}
