//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_PROTOCOL_PARSE_HPP
#define NATIVEPG_PROTOCOL_PARSE_HPP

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

// TODO: rename parse functions

/// TODO: document
struct parse_t
{
    static constexpr unsigned char message_type = static_cast<unsigned char>('P');

    /// The name of the destination prepared statement (an empty string selects the unnamed prepared
    /// statement).
    std::string_view statement_name;

    /// The query string to be parsed.
    std::string_view query;

    /// Expected parameter data types, as OIDs. A zero OID leaves the type unspecified.
    std::span<const std::int32_t> parameter_type_oids;
};

/// TODO: document
std::error_code serialize(const parse_t& msg, std::vector<unsigned char>& to);

/// TODO: document
struct parse_complete
{
};

/// TODO: document
inline std::error_code parse(std::span<const unsigned char> data, parse_complete&)
{
    return detail::check_empty(data);
}

}  // namespace protocol
}  // namespace nativepg

#endif
