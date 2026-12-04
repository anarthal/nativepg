//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include <boost/asio/disposition.hpp>
#include <boost/assert.hpp>
#include <boost/throw_exception.hpp>

#include <exception>
#include <system_error>

#include "nativepg/client_errc.hpp"
#include "nativepg/extended_error.hpp"
#include "nativepg/protocol/notice_error.hpp"

using namespace nativepg;

namespace {

static const char* error_to_string(client_errc error)
{
    switch (error)
    {
        case client_errc::incomplete_message: return "incomplete_message";
        case client_errc::extra_bytes: return "extra_bytes";
        case client_errc::protocol_value_error: return "protocol_value_error";
        case client_errc::value_too_big: return "value_too_big";
        case client_errc::invalid_base64: return "invalid_base64";
        case client_errc::invalid_scram_message: return "invalid_scram_message";
        case client_errc::mandatory_scram_extension_not_supported:
            return "mandatory_scram_extension_not_supported";
        case client_errc::scram_mechanisms_unsupported: return "scram_mechanisms_unsupported";
        case client_errc::scram_invalid_nonce: return "scram_invalid_nonce";
        case client_errc::scram_invalid_server_signature: return "scram_invalid_server_signature";
        case client_errc::unexpected_message: return "unexpected_message";
        case client_errc::incompatible_response_length: return "incompatible_response_length";
        case client_errc::incompatible_response_type: return "incompatible_response_type";
        case client_errc::unexpected_null: return "unexpected_null";
        case client_errc::incompatible_field_type: return "incompatible_field_type";
        case client_errc::field_not_found: return "field_not_found";
        case client_errc::incompatible_row_length: return "incompatible_row_length";
        case client_errc::auth_kerberos_v5_unsupported: return "auth_kerberos_v5_unsupported";
        case client_errc::auth_cleartext_password_unsupported: return "auth_cleartext_password_unsupported";
        case client_errc::auth_md5_password_unsupported: return "auth_md5_password_unsupported";
        case client_errc::auth_gss_unsupported: return "auth_gss_unsupported";
        case client_errc::auth_sspi_unsupported: return "auth_sspi_unsupported";
        case client_errc::empty_request: return "empty_request";
        case client_errc::request_ends_without_sync: return "request_ends_without_sync";
        case client_errc::request_mixes_simple_advanced_protocols:
            return "request_mixes_simple_advanced_protocols";
        case client_errc::step_skipped: return "step_skipped";
        case client_errc::unknown_openssl_error: return "unknown_openssl_error";
        case client_errc::unmatched_request: return "unmatched_request";
        case client_errc::needs_more: return "needs_more";
        case client_errc::num_format_codes_mismatch: return "num_format_codes_mismatch";
        case client_errc::serialize_null: return "serialize_null";
        case client_errc::unsupported_encoding: return "unsupported_encoding";
        case client_errc::null_byte: return "null_byte";
        case client_errc::already_running: return "already_running";
        case client_errc::invalid_state: return "invalid_state";
        case client_errc::copy_in: return "copy_in";
        case client_errc::copy_in_not_last: return "copy_in_not_last";
        case client_errc::requires_exclusive: return "requires_exclusive";
        case client_errc::copy_incomplete_transfer: return "copy_incomplete_transfer";
        case client_errc::not_connected: return "not_connected";
        default: return "<unknown nativepg client error>";
    }
}

class client_category final : public std::error_category
{
public:
    const char* name() const noexcept final override { return "nativepg.client"; }
    std::string message(int ev) const final override { return error_to_string(static_cast<client_errc>(ev)); }
};

static client_category g_clicat;

}  // namespace

const std::error_category& nativepg::get_client_category() { return g_clicat; }

void diagnostics::assign(const protocol::error_response& err)
{
    msg_ = err.severity.value_or("<Server error with unknown severity>");
    msg_ += ": ";
    msg_ += err.sqlstate.value_or("<unknown SQLSTATE>");
    msg_ += ": ";
    msg_ += err.message.value_or("<unknown error>");
    // TODO: add more info here
}

void boost::asio::disposition_traits<extended_error>::throw_exception(const nativepg::extended_error& d)
{
    boost::throw_exception(std::system_error(d.code, std::string(d.diag.message())));
}

std::exception_ptr boost::asio::disposition_traits<extended_error>::to_exception_ptr(
    const nativepg::extended_error& d
) noexcept
{
    return std::make_exception_ptr(std::system_error(d.code, std::string(d.diag.message())));
}

void nativepg::throw_exception_from_error(const extended_error& err, boost::source_location loc)
{
    if (err.code)
    {
        boost::throw_exception(std::system_error(err.code, std::string(err.diag.message())), loc);
    }
}
