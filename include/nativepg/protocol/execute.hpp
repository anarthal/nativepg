//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_PROTOCOL_EXECUTE_HPP
#define NATIVEPG_PROTOCOL_EXECUTE_HPP

#include <cstdint>
#include <span>
#include <string_view>
#include <system_error>
#include <vector>

#include "nativepg/protocol/common.hpp"

/// The nativepg namespace (this comment is required by MrDocs).
namespace nativepg {

/// The nativepg::protocol namespace (this comment is required by MrDocs).
namespace protocol {

/// TODO: document
struct execute
{
    /// The name of the portal to execute (an empty string selects the unnamed portal).
    std::string_view portal_name;

    /// Maximum number of rows to return, if portal contains a query that returns rows (ignored otherwise).
    /// Zero denotes “no limit”.
    std::int32_t max_num_rows;
};

/// TODO: document
std::error_code serialize(const execute& msg, std::vector<unsigned char>& to);

/// May only be sent as a response to execute
struct portal_suspended
{
};

/// TODO: document
inline std::error_code parse(std::span<const unsigned char> data, portal_suspended&)
{
    return detail::check_empty(data);
}

}  // namespace protocol
}  // namespace nativepg

#endif
