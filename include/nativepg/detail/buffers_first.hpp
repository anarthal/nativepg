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

inline constexpr std::size_t buffers_first_max_size = 10u;
using buffers_first_type = boost::container::static_vector<boost::capy::const_buffer, buffers_first_max_size>;

// TODO: implement
template <boost::capy::ConstBufferSequence Buffers>
buffers_first_type buffers_first(Buffers&& buffs);

}  // namespace nativepg::detail

#endif
