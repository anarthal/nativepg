//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_TEST_AS_PRINTABLE_BUFFERS_HPP
#define NATIVEPG_TEST_AS_PRINTABLE_BUFFERS_HPP

#include <boost/capy/buffers.hpp>

#include <ostream>
#include <ranges>

namespace nativepg::test {

// const_buffer has neither operator== nor operator<<
struct buffer_wrapper
{
    boost::capy::const_buffer b;

    friend bool operator==(const buffer_wrapper& lhs, const buffer_wrapper& rhs)
    {
        return lhs.b.data() == rhs.b.data() && lhs.b.size() == rhs.b.size();
    }
    friend std::ostream& operator<<(std::ostream& os, const buffer_wrapper& v)
    {
        return os << "{ " << v.b.data() << ", " << v.b.size() << " }";
    }
};

// Transforms a range of buffers into a range that can be compared
// and printed, for use with test_range_eq
constexpr auto as_printable_buffers = std::ranges::views::transform([](boost::capy::const_buffer b) {
    return buffer_wrapper{b};
});

}  // namespace nativepg::test

#endif
