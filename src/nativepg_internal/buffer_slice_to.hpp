//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_BUFFER_SLICE_TO_HPP
#define NATIVEPG_BUFFER_SLICE_TO_HPP

#include <boost/capy/buffers.hpp>

#include <cstddef>
#include <span>

namespace nativepg::detail {

template <class Container>
    requires requires(Container& c) { c.push_back(boost::capy::const_buffer{}); }
void buffer_slice_to(
    std::span<const boost::capy::const_buffer> buffers,
    std::size_t byte_offset,
    std::size_t byte_length,
    Container& output
);

}  // namespace nativepg::detail

#endif
