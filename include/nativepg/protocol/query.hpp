//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_PROTOCOL_QUERY_HPP
#define NATIVEPG_PROTOCOL_QUERY_HPP

#include <string_view>
#include <system_error>
#include <vector>

/// The nativepg namespace (this comment is required by MrDocs).
namespace nativepg {

/// The nativepg::protocol namespace (this comment is required by MrDocs).
namespace protocol {

/// TODO: document
struct query
{
    // TODO: allow for generators and vector I/O

    /// The query string itself.
    std::string_view query;
};

/// TODO: document
std::error_code serialize(query, std::vector<unsigned char>& to);

}  // namespace protocol
}  // namespace nativepg

#endif
