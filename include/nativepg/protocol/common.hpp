//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_PROTOCOL_COMMON_HPP
#define NATIVEPG_PROTOCOL_COMMON_HPP

#include <cstdint>
#include <span>
#include <system_error>

#include "nativepg/client_errc.hpp"

/// The nativepg namespace (this comment is required by MrDocs).
namespace nativepg {

/// The nativepg::protocol namespace (this comment is required by MrDocs).
namespace protocol {

namespace detail {

inline std::error_code check_empty(std::span<const unsigned char> data)
{
    return data.empty() ? std::error_code() : std::error_code(client_errc::extra_bytes);
}

}  // namespace detail

/// TODO: document
enum class format_code : std::int16_t
{
    text = 0,

    binary = 1,
};

/// TODO: document
enum class portal_or_statement : std::int8_t
{
    statement = 'S',

    portal = 'P',
};

}  // namespace protocol
}  // namespace nativepg

#endif
