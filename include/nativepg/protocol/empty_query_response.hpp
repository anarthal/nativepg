//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_PROTOCOL_EMPTY_QUERY_RESPONSE_HPP
#define NATIVEPG_PROTOCOL_EMPTY_QUERY_RESPONSE_HPP

#include <span>
#include <system_error>

#include "nativepg/protocol/common.hpp"

/// The nativepg namespace (this comment is required by MrDocs).
namespace nativepg {

/// The nativepg::protocol namespace (this comment is required by MrDocs).
namespace protocol {

/// TODO: document
struct empty_query_response
{
};

/// TODO: document
inline std::error_code parse(std::span<const unsigned char> data, empty_query_response&)
{
    return detail::check_empty(data);
}

}  // namespace protocol
}  // namespace nativepg

#endif
