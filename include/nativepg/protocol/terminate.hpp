//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_PROTOCOL_TERMINATE_HPP
#define NATIVEPG_PROTOCOL_TERMINATE_HPP

#include <system_error>
#include <vector>

/// The nativepg namespace (this comment is required by MrDocs).
namespace nativepg {

/// The nativepg::protocol namespace (this comment is required by MrDocs).
namespace protocol {

/// TODO: document
struct terminate
{
};

/// TODO: document
std::error_code serialize(terminate, std::vector<unsigned char>& to);

}  // namespace protocol
}  // namespace nativepg

#endif
