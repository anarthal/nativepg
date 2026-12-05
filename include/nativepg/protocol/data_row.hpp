//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_PROTOCOL_DATA_ROW_HPP
#define NATIVEPG_PROTOCOL_DATA_ROW_HPP

#include <span>
#include <system_error>

#include "nativepg/field_view.hpp"
#include "nativepg/protocol/views.hpp"

/// The nativepg namespace (this comment is required by MrDocs).
namespace nativepg {

/// The nativepg::protocol namespace (this comment is required by MrDocs).
namespace protocol {
namespace detail {

// Collections impl
template <>
struct forward_traits<field_view>
{
    static field_view dereference(const unsigned char* data);
    static const unsigned char* advance(const unsigned char* data);
};

}  // namespace detail

/// TODO: document
struct data_row
{
    /// The actual values. Contains a field_view per column,
    /// containing the serialized value, or a NULL
    forward_parsing_view<field_view> columns;
};

/// TODO: document
std::error_code parse(std::span<const unsigned char> data, data_row& to);

}  // namespace protocol
}  // namespace nativepg

#endif
