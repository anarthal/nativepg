//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_BUFFERS_FIRST_HPP
#define NATIVEPG_BUFFERS_FIRST_HPP

#include <boost/capy/buffers.hpp>
#include <boost/container/static_vector.hpp>

#include <cstddef>

namespace nativepg::detail {

inline constexpr std::size_t buffers_first_max_size = 13u;
using buffers_first_type = boost::container::static_vector<boost::capy::const_buffer, buffers_first_max_size>;

// Returns the first buffers_first_max_size buffers in the given sequence,
// or all of them, if the sequence contains less.
// TODO: I don't love having static_vector in a public header
template <boost::capy::ConstBufferSequence Buffers>
buffers_first_type buffers_first(Buffers&& buffs)
{
    buffers_first_type res;
    auto it = boost::capy::buffer_sequence_begin(buffs);
    const auto last = boost::capy::buffer_sequence_end(buffs);
    for (; it != last && res.size() < buffers_first_max_size; ++it)
        res.push_back(boost::capy::const_buffer(*it));
    return res;
}

}  // namespace nativepg::detail

#endif
