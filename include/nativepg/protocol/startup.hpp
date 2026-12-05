//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_PROTOCOL_STARTUP_HPP
#define NATIVEPG_PROTOCOL_STARTUP_HPP

#include <array>
#include <optional>
#include <span>
#include <string_view>
#include <system_error>
#include <vector>

#include "nativepg/protocol/common.hpp"
#include "nativepg/protocol/views.hpp"

/// The nativepg namespace (this comment is required by MrDocs).
namespace nativepg {

/// The nativepg::protocol namespace (this comment is required by MrDocs).
namespace protocol {
namespace detail {

// Collections
template <>
struct forward_traits<std::string_view>
{
    static std::string_view dereference(const unsigned char* data);
    static const unsigned char* advance(const unsigned char* data);
};

}  // namespace detail

/// TODO: document
struct startup_message
{
    /// The database user name to connect as. Required; there is no default.
    std::string_view user;

    /// The database to connect to. Defaults to the user name. Leave empty for no database
    std::optional<std::string_view> database;

    /// Additional key/value settings
    /// (TODO: investigate: can we place here any config value that can be used with SET ... TO ...?)
    std::span<const std::pair<std::string_view, std::string_view>> params;
};

/// TODO: document
std::error_code serialize(const startup_message& msg, std::vector<unsigned char>& to);

/// TODO: document
struct ssl_request
{
};

/// TODO: document
std::error_code serialize(ssl_request msg, std::vector<unsigned char>& to);

/// TODO: document
struct password
{
    /// The password (encrypted, if requested). TODO: does this really have NULL terminator??
    std::string_view password;
};

/// TODO: document
std::error_code serialize(const password& msg, std::vector<unsigned char>& to);

/// Authentication messages require parsing the following 4 bytes, too
struct authentication_ok
{
};

/// TODO: document
inline std::error_code parse(std::span<const unsigned char> data, authentication_ok&)
{
    return detail::check_empty(data);
}

/// TODO: document
struct authentication_kerberos_v5
{
};

/// TODO: document
inline std::error_code parse(std::span<const unsigned char> data, authentication_kerberos_v5&)
{
    return detail::check_empty(data);
}

/// TODO: document
struct authentication_cleartext_password
{
};

/// TODO: document
inline std::error_code parse(std::span<const unsigned char> data, authentication_cleartext_password&)
{
    return detail::check_empty(data);
}

/// TODO: document
struct authentication_md5_password
{
    /// The salt to use when encrypting the password.
    std::array<unsigned char, 4> salt;
};

/// TODO: document
std::error_code parse(std::span<const unsigned char> data, authentication_md5_password&);

/// TODO: document
struct authentication_gss
{
};

/// TODO: document
inline std::error_code parse(std::span<const unsigned char> data, authentication_gss&)
{
    return detail::check_empty(data);
}

/// TODO: document
struct authentication_gss_continue
{
    /// GSSAPI or SSPI authentication data.
    std::span<const unsigned char> data;
};

/// TODO: document
inline std::error_code parse(std::span<const unsigned char> data, authentication_gss_continue& to)
{
    to.data = data;
    return {};
}

/// TODO: document
struct authentication_sspi
{
};

/// TODO: document
inline std::error_code parse(std::span<const unsigned char> data, authentication_sspi&)
{
    return detail::check_empty(data);
}

/// TODO: document
struct authentication_sasl
{
    /// List of SASL authentication mechanisms, in the server's order of preference
    forward_parsing_view<std::string_view> mechanisms;
};

/// TODO: document
std::error_code parse(std::span<const unsigned char> data, authentication_sasl&);

/// TODO: document
struct authentication_sasl_continue
{
    /// SASL data, specific to the SASL mechanism being used.
    std::span<const unsigned char> data;
};

/// TODO: document
inline std::error_code parse(std::span<const unsigned char> data, authentication_sasl_continue& to)
{
    to.data = data;
    return {};
}

/// TODO: document
struct authentication_sasl_final
{
    /// SASL outcome "additional data", specific to the SASL mechanism being used.
    std::span<const unsigned char> data;
};

/// TODO: document
inline std::error_code parse(std::span<const unsigned char> data, authentication_sasl_final& to)
{
    to.data = data;
    return {};
}

// TODO: do we want to expose a fn to parse any authentication message? (they share message code, type is
// determined with the following bytes)

/// TODO: document
struct negotiate_protocol_version
{
    /// Newest minor protocol version supported by the server for the major protocol version requested by the
    /// client.
    std::int32_t minor_version;

    /// Options not recognized by the server
    forward_parsing_view<std::string_view> non_recognized_options;
};

/// TODO: document
std::error_code parse(std::span<const unsigned char> data, negotiate_protocol_version& to);

}  // namespace protocol
}  // namespace nativepg

#endif
