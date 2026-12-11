//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/assert/source_location.hpp>
#include <boost/capy/buffers.hpp>
#include <boost/core/lightweight_test.hpp>

#include <array>
#include <cstddef>
#include <iostream>
#include <list>
#include <ostream>
#include <ranges>
#include <span>
#include <vector>

#include "nativepg/detail/buffers_first.hpp"
#include "test_utils/test_range_eq.hpp"

using boost::capy::const_buffer;
using boost::capy::mutable_buffer;
using nativepg::detail::buffers_first;
using nativepg::detail::buffers_first_max_size;
using nativepg::detail::buffers_first_type;
using namespace nativepg::test;

namespace {

// Storage that the test buffers point to. Contents are irrelevant,
// since buffers_first() just copies buffer references around
std::array<unsigned char, 256> storage{};

// Creates a buffer with a distinctive address/size pair, so we can
// tell buffers apart when checking results
const_buffer make_test_buffer(std::size_t i) { return const_buffer(storage.data() + i, i + 1u); }

std::vector<const_buffer> make_test_buffers(std::size_t n)
{
    std::vector<const_buffer> res;
    res.reserve(n);
    for (std::size_t i = 0u; i < n; ++i)
        res.push_back(make_test_buffer(i));
    return res;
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

bool check_buffers(
    const buffers_first_type& actual,
    std::span<const const_buffer> expected,
    boost::source_location loc = BOOST_CURRENT_LOCATION
)
{
    return test_range_eq(actual | as_printable_buffers, expected | as_printable_buffers, loc);
}

// A single buffer is a valid (one element) buffer sequence
void test_single_const_buffer()
{
    auto buff = make_test_buffer(3u);
    auto expected = std::array<const_buffer, 1>{{buff}};
    check_buffers(buffers_first(buff), expected);
}

// Anything convertible to const_buffer works, too
void test_single_mutable_buffer()
{
    mutable_buffer buff(storage.data() + 5u, 8u);
    auto expected = std::array<const_buffer, 1>{{const_buffer(buff)}};
    check_buffers(buffers_first(buff), expected);
}

void test_empty_range()
{
    std::vector<const_buffer> buffs;
    check_buffers(buffers_first(buffs), {});
}

// Ranges with less elements than the maximum are returned as-is
void test_range_below_max()
{
    for (std::size_t n = 1u; n < buffers_first_max_size; ++n)
    {
        auto buffs = make_test_buffers(n);
        if (!check_buffers(buffers_first(buffs), buffs))
            std::cerr << "  Called with n = " << n << std::endl;
    }
}

// A range with exactly the maximum number of elements is returned as-is
void test_range_exactly_max()
{
    auto buffs = make_test_buffers(buffers_first_max_size);
    check_buffers(buffers_first(buffs), buffs);
}

// Ranges with more elements than the maximum get truncated
void test_range_above_max()
{
    for (std::size_t n : {buffers_first_max_size + 1u, buffers_first_max_size + 2u, std::size_t(30)})
    {
        auto buffs = make_test_buffers(n);
        auto expected = std::span<const const_buffer>(buffs).first(buffers_first_max_size);
        if (!check_buffers(buffers_first(buffs), expected))
            std::cerr << "  Called with n = " << n << std::endl;
    }
}

// Bidirectional (non random-access) ranges are supported
void test_bidirectional_range()
{
    // Below the maximum
    auto expected = make_test_buffers(4u);
    std::list<const_buffer> buffs(expected.begin(), expected.end());
    check_buffers(buffers_first(buffs), expected);

    // Above the maximum
    expected = make_test_buffers(buffers_first_max_size + 3u);
    buffs.assign(expected.begin(), expected.end());
    check_buffers(
        buffers_first(buffs),
        std::span<const const_buffer>(expected).first(buffers_first_max_size)
    );
}

// Ranges of types convertible to const_buffer are supported
void test_range_of_mutable_buffers()
{
    std::vector<mutable_buffer> buffs;
    std::vector<const_buffer> expected;
    for (std::size_t i = 0u; i < buffers_first_max_size + 2u; ++i)
    {
        buffs.emplace_back(storage.data() + i, i + 1u);
        expected.push_back(const_buffer(buffs.back()));
    }
    check_buffers(
        buffers_first(buffs),
        std::span<const const_buffer>(expected).first(buffers_first_max_size)
    );
}

// Const and rvalue sequences are supported
void test_value_categories()
{
    const auto buffs = make_test_buffers(3u);
    check_buffers(buffers_first(buffs), buffs);
    check_buffers(buffers_first(make_test_buffers(3u)), buffs);
}

// Zero-sized buffers are not filtered out
void test_empty_buffers()
{
    std::vector<const_buffer> buffs{
        const_buffer(storage.data(), 0u),
        const_buffer(storage.data() + 1u, 2u),
        const_buffer(),
    };
    check_buffers(buffers_first(buffs), buffs);
}

}  // namespace

int main()
{
    test_single_const_buffer();
    test_single_mutable_buffer();
    test_empty_range();
    test_range_below_max();
    test_range_exactly_max();
    test_range_above_max();
    test_bidirectional_range();
    test_range_of_mutable_buffers();
    test_value_categories();
    test_empty_buffers();

    return boost::report_errors();
}
