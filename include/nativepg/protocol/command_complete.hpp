//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_PROTOCOL_COMMAND_COMPLETE_HPP
#define NATIVEPG_PROTOCOL_COMMAND_COMPLETE_HPP

#include <span>
#include <string_view>
#include <system_error>

/// The nativepg namespace (this comment is required by MrDocs).
namespace nativepg {

/// The nativepg::protocol namespace (this comment is required by MrDocs).
namespace protocol {

/// TODO: document
struct command_complete
{
    /// The command tag. This is usually a single word that identifies which SQL command was completed.
    std::string_view tag;
};

/// TODO: document
std::error_code parse(std::span<const unsigned char> data, command_complete& to);

}  // namespace protocol
}  // namespace nativepg

#endif
