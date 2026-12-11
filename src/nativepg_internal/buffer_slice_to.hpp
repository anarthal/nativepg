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

// Appends to output the buffers describing the byte range
// [byte_offset, byte_offset + byte_length) of the buffer sequence buffers.
// byte_offset and byte_length are clamped to the total size of buffers.
// Basic exception guarantee: if push_back throws, output is left modified.
// TODO: this is a workaround for Capy removing buffer_slice.
//   The right way to do this is to extract all the sans-io bits from write_some_copy_data
//   into functions, so we don't iterate the buffers several times.
template <class Container>
    requires requires(Container& c) { c.push_back(boost::capy::const_buffer{}); }
void buffer_slice_to(
    std::span<const boost::capy::const_buffer> buffers,
    std::size_t byte_offset,
    std::size_t byte_length,
    Container& output
)
{
    auto it = buffers.begin();
    const auto last = buffers.end();

    // Skip whole buffers until we reach byte_offset
    for (; it != last; ++it)
    {
        const std::size_t sz = it->size();
        if (byte_offset < sz)
            break;
        byte_offset -= sz;
    }

    // Emit buffers until we've covered byte_length bytes
    for (; it != last && byte_length > 0u; ++it)
    {
        // Trim the front of the first buffer (a no-op for the rest)
        boost::capy::const_buffer buff = *it;
        buff += byte_offset;
        byte_offset = 0u;

        // Trim the back of the last buffer (a no-op for the rest)
        if (byte_length < buff.size())
            buff = boost::capy::const_buffer(buff.data(), byte_length);

        byte_length -= buff.size();
        output.push_back(buff);
    }
}

}  // namespace nativepg::detail

#endif
