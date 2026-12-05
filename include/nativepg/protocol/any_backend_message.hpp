//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_PROTOCOL_ANY_BACKEND_MESSAGE_HPP
#define NATIVEPG_PROTOCOL_ANY_BACKEND_MESSAGE_HPP

#include <boost/assert.hpp>

#include <cstdint>
#include <span>

#include "nativepg/protocol/async.hpp"
#include "nativepg/protocol/bind.hpp"
#include "nativepg/protocol/close.hpp"
#include "nativepg/protocol/command_complete.hpp"
#include "nativepg/protocol/copy.hpp"
#include "nativepg/protocol/data_row.hpp"
#include "nativepg/protocol/describe.hpp"
#include "nativepg/protocol/empty_query_response.hpp"
#include "nativepg/protocol/execute.hpp"
#include "nativepg/protocol/notice_error.hpp"
#include "nativepg/protocol/parse.hpp"
#include "nativepg/protocol/ready_for_query.hpp"
#include "nativepg/protocol/startup.hpp"

/// The nativepg namespace (this comment is required by MrDocs).
namespace nativepg {

/// The nativepg::protocol namespace (this comment is required by MrDocs).
namespace protocol {

/// Contains any of the messages that we may receive from the backend.
/// Hand-rolled variant-like type.
class any_backend_message
{
    [[noreturn]] static void throw_invalid_argument();

public:
    enum class kind
    {
        /// TODO: document
        none,

        /// TODO: document
        authentication_ok,

        /// TODO: document
        authentication_kerberos_v5,

        /// TODO: document
        authentication_cleartext_password,

        /// TODO: document
        authentication_md5_password,

        /// TODO: document
        authentication_gss,

        /// TODO: document
        authentication_gss_continue,

        /// TODO: document
        authentication_sspi,

        /// TODO: document
        authentication_sasl,

        /// TODO: document
        authentication_sasl_continue,

        /// TODO: document
        authentication_sasl_final,

        /// TODO: document
        backend_key_data,

        /// TODO: document
        bind_complete,

        /// TODO: document
        close_complete,

        /// TODO: document
        command_complete,

        /// TODO: document
        copy_data,

        /// TODO: document
        copy_done,

        /// TODO: document
        copy_fail,

        /// TODO: document
        copy_in_response,

        /// TODO: document
        copy_out_response,

        /// TODO: document
        copy_both_response,

        /// TODO: document
        data_row,

        /// TODO: document
        empty_query_response,

        /// TODO: document
        error_response,

        /// TODO: document
        negotiate_protocol_version,

        /// TODO: document
        no_data,

        /// TODO: document
        notice_response,

        /// TODO: document
        notification_response,

        /// TODO: document
        parameter_description,

        /// TODO: document
        parameter_status,

        /// TODO: document
        parse_complete,

        /// TODO: document
        portal_suspended,

        /// TODO: document
        ready_for_query,

        /// TODO: document
        field_description,

        /// TODO: document
        row_description,
    };

    /// Default constructor: constructs an invalid message
    any_backend_message() noexcept : kind_(kind::none), none_{} {}

    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const authentication_ok& v) noexcept
        : kind_(kind::authentication_ok), authentication_ok_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const authentication_kerberos_v5& v) noexcept
        : kind_(kind::authentication_kerberos_v5), authentication_kerberos_v5_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const authentication_cleartext_password& v) noexcept
        : kind_(kind::authentication_cleartext_password), authentication_cleartext_password_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const authentication_md5_password& v) noexcept
        : kind_(kind::authentication_md5_password), authentication_md5_password_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const authentication_gss& v) noexcept
        : kind_(kind::authentication_gss), authentication_gss_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const authentication_gss_continue& v) noexcept
        : kind_(kind::authentication_gss_continue), authentication_gss_continue_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const authentication_sspi& v) noexcept
        : kind_(kind::authentication_sspi), authentication_sspi_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const authentication_sasl& v) noexcept
        : kind_(kind::authentication_sasl), authentication_sasl_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const authentication_sasl_continue& v) noexcept
        : kind_(kind::authentication_sasl_continue), authentication_sasl_continue_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const authentication_sasl_final& v) noexcept
        : kind_(kind::authentication_sasl_final), authentication_sasl_final_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const backend_key_data& v) noexcept
        : kind_(kind::backend_key_data), backend_key_data_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const bind_complete& v) noexcept : kind_(kind::bind_complete), bind_complete_(v) {}
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const close_complete& v) noexcept : kind_(kind::close_complete), close_complete_(v) {}
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const command_complete& v) noexcept
        : kind_(kind::command_complete), command_complete_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const copy_data& v) noexcept : kind_(kind::copy_data), copy_data_(v) {}
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const copy_done& v) noexcept : kind_(kind::copy_done), copy_done_(v) {}
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const copy_fail& v) noexcept : kind_(kind::copy_fail), copy_fail_(v) {}
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const copy_in_response& v) noexcept
        : kind_(kind::copy_in_response), copy_in_response_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const copy_out_response& v) noexcept
        : kind_(kind::copy_out_response), copy_out_response_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const copy_both_response& v) noexcept
        : kind_(kind::copy_both_response), copy_both_response_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const data_row& v) noexcept : kind_(kind::data_row), data_row_(v) {}
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const empty_query_response& v) noexcept
        : kind_(kind::empty_query_response), empty_query_response_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const error_response& v) noexcept : kind_(kind::error_response), error_response_(v) {}
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const negotiate_protocol_version& v) noexcept
        : kind_(kind::negotiate_protocol_version), negotiate_protocol_version_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const no_data& v) noexcept : kind_(kind::no_data), no_data_(v) {}
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const notice_response& v) noexcept : kind_(kind::notice_response), notice_response_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const notification_response& v) noexcept
        : kind_(kind::notification_response), notification_response_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const parameter_description& v) noexcept
        : kind_(kind::parameter_description), parameter_description_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const parameter_status& v) noexcept
        : kind_(kind::parameter_status), parameter_status_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const parse_complete& v) noexcept : kind_(kind::parse_complete), parse_complete_(v) {}
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const portal_suspended& v) noexcept
        : kind_(kind::portal_suspended), portal_suspended_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const ready_for_query& v) noexcept : kind_(kind::ready_for_query), ready_for_query_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const field_description& v) noexcept
        : kind_(kind::field_description), field_description_(v)
    {
    }
    /// Constructors from types (intentionally non-explicit)
    any_backend_message(const row_description& v) noexcept : kind_(kind::row_description), row_description_(v)
    {
    }

    /// Gets the kind
    kind type() const noexcept { return kind_; }

    /// Getters. Precondition: type() should match
    const authentication_ok& get_authentication_ok() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::authentication_ok);
        return authentication_ok_;
    }
    /// Getters. Precondition: type() should match
    const authentication_kerberos_v5& get_authentication_kerberos_v5() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::authentication_kerberos_v5);
        return authentication_kerberos_v5_;
    }
    /// Getters. Precondition: type() should match
    const authentication_cleartext_password& get_authentication_cleartext_password() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::authentication_cleartext_password);
        return authentication_cleartext_password_;
    }
    /// Getters. Precondition: type() should match
    const authentication_md5_password& get_authentication_md5_password() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::authentication_md5_password);
        return authentication_md5_password_;
    }
    /// Getters. Precondition: type() should match
    const authentication_gss& get_authentication_gss() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::authentication_gss);
        return authentication_gss_;
    }
    /// Getters. Precondition: type() should match
    const authentication_gss_continue& get_authentication_gss_continue() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::authentication_gss_continue);
        return authentication_gss_continue_;
    }
    /// Getters. Precondition: type() should match
    const authentication_sspi& get_authentication_sspi() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::authentication_sspi);
        return authentication_sspi_;
    }
    /// Getters. Precondition: type() should match
    const authentication_sasl& get_authentication_sasl() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::authentication_sasl);
        return authentication_sasl_;
    }
    /// Getters. Precondition: type() should match
    const authentication_sasl_continue& get_authentication_sasl_continue() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::authentication_sasl_continue);
        return authentication_sasl_continue_;
    }
    /// Getters. Precondition: type() should match
    const authentication_sasl_final& get_authentication_sasl_final() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::authentication_sasl_final);
        return authentication_sasl_final_;
    }
    /// Getters. Precondition: type() should match
    const backend_key_data& get_backend_key_data() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::backend_key_data);
        return backend_key_data_;
    }
    /// Getters. Precondition: type() should match
    const bind_complete& get_bind_complete() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::bind_complete);
        return bind_complete_;
    }
    /// Getters. Precondition: type() should match
    const close_complete& get_close_complete() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::close_complete);
        return close_complete_;
    }
    /// Getters. Precondition: type() should match
    const command_complete& get_command_complete() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::command_complete);
        return command_complete_;
    }
    /// Getters. Precondition: type() should match
    const copy_data& get_copy_data() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::copy_data);
        return copy_data_;
    }
    /// Getters. Precondition: type() should match
    const copy_done& get_copy_done() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::copy_done);
        return copy_done_;
    }
    /// Getters. Precondition: type() should match
    const copy_fail& get_copy_fail() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::copy_fail);
        return copy_fail_;
    }
    /// Getters. Precondition: type() should match
    const copy_in_response& get_copy_in_response() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::copy_in_response);
        return copy_in_response_;
    }
    /// Getters. Precondition: type() should match
    const copy_out_response& get_copy_out_response() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::copy_out_response);
        return copy_out_response_;
    }
    /// Getters. Precondition: type() should match
    const copy_both_response& get_copy_both_response() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::copy_both_response);
        return copy_both_response_;
    }
    /// Getters. Precondition: type() should match
    const data_row& get_data_row() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::data_row);
        return data_row_;
    }
    /// Getters. Precondition: type() should match
    const empty_query_response& get_empty_query_response() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::empty_query_response);
        return empty_query_response_;
    }
    /// Getters. Precondition: type() should match
    const error_response& get_error_response() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::error_response);
        return error_response_;
    }
    /// Getters. Precondition: type() should match
    const negotiate_protocol_version& get_negotiate_protocol_version() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::negotiate_protocol_version);
        return negotiate_protocol_version_;
    }
    /// Getters. Precondition: type() should match
    const no_data& get_no_data() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::no_data);
        return no_data_;
    }
    /// Getters. Precondition: type() should match
    const notice_response& get_notice_response() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::notice_response);
        return notice_response_;
    }
    /// Getters. Precondition: type() should match
    const notification_response& get_notification_response() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::notification_response);
        return notification_response_;
    }
    /// Getters. Precondition: type() should match
    const parameter_description& get_parameter_description() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::parameter_description);
        return parameter_description_;
    }
    /// Getters. Precondition: type() should match
    const parameter_status& get_parameter_status() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::parameter_status);
        return parameter_status_;
    }
    /// Getters. Precondition: type() should match
    const parse_complete& get_parse_complete() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::parse_complete);
        return parse_complete_;
    }
    /// Getters. Precondition: type() should match
    const portal_suspended& get_portal_suspended() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::portal_suspended);
        return portal_suspended_;
    }
    /// Getters. Precondition: type() should match
    const ready_for_query& get_ready_for_query() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::ready_for_query);
        return ready_for_query_;
    }
    /// Getters. Precondition: type() should match
    const field_description& get_field_description() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::field_description);
        return field_description_;
    }
    /// Getters. Precondition: type() should match
    const row_description& get_row_description() const noexcept
    {
        BOOST_ASSERT(kind_ == kind::row_description);
        return row_description_;
    }

    /// Checked getters. Throw if the actual kind doesn't match.
    const authentication_ok& as_authentication_ok() const
    {
        if (kind_ != kind::authentication_ok)
            throw_invalid_argument();
        return authentication_ok_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const authentication_kerberos_v5& as_authentication_kerberos_v5() const
    {
        if (kind_ != kind::authentication_kerberos_v5)
            throw_invalid_argument();
        return authentication_kerberos_v5_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const authentication_cleartext_password& as_authentication_cleartext_password() const
    {
        if (kind_ != kind::authentication_cleartext_password)
            throw_invalid_argument();
        return authentication_cleartext_password_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const authentication_md5_password& as_authentication_md5_password() const
    {
        if (kind_ != kind::authentication_md5_password)
            throw_invalid_argument();
        return authentication_md5_password_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const authentication_gss& as_authentication_gss() const
    {
        if (kind_ != kind::authentication_gss)
            throw_invalid_argument();
        return authentication_gss_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const authentication_gss_continue& as_authentication_gss_continue() const
    {
        if (kind_ != kind::authentication_gss_continue)
            throw_invalid_argument();
        return authentication_gss_continue_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const authentication_sspi& as_authentication_sspi() const
    {
        if (kind_ != kind::authentication_sspi)
            throw_invalid_argument();
        return authentication_sspi_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const authentication_sasl& as_authentication_sasl() const
    {
        if (kind_ != kind::authentication_sasl)
            throw_invalid_argument();
        return authentication_sasl_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const authentication_sasl_continue& as_authentication_sasl_continue() const
    {
        if (kind_ != kind::authentication_sasl_continue)
            throw_invalid_argument();
        return authentication_sasl_continue_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const authentication_sasl_final& as_authentication_sasl_final() const
    {
        if (kind_ != kind::authentication_sasl_final)
            throw_invalid_argument();
        return authentication_sasl_final_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const backend_key_data& as_backend_key_data() const
    {
        if (kind_ != kind::backend_key_data)
            throw_invalid_argument();
        return backend_key_data_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const bind_complete& as_bind_complete() const
    {
        if (kind_ != kind::bind_complete)
            throw_invalid_argument();
        return bind_complete_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const close_complete& as_close_complete() const
    {
        if (kind_ != kind::close_complete)
            throw_invalid_argument();
        return close_complete_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const command_complete& as_command_complete() const
    {
        if (kind_ != kind::command_complete)
            throw_invalid_argument();
        return command_complete_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const copy_data& as_copy_data() const
    {
        if (kind_ != kind::copy_data)
            throw_invalid_argument();
        return copy_data_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const copy_done& as_copy_done() const
    {
        if (kind_ != kind::copy_done)
            throw_invalid_argument();
        return copy_done_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const copy_fail& as_copy_fail() const
    {
        if (kind_ != kind::copy_fail)
            throw_invalid_argument();
        return copy_fail_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const copy_in_response& as_copy_in_response() const
    {
        if (kind_ != kind::copy_in_response)
            throw_invalid_argument();
        return copy_in_response_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const copy_out_response& as_copy_out_response() const
    {
        if (kind_ != kind::copy_out_response)
            throw_invalid_argument();
        return copy_out_response_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const copy_both_response& as_copy_both_response() const
    {
        if (kind_ != kind::copy_both_response)
            throw_invalid_argument();
        return copy_both_response_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const data_row& as_data_row() const
    {
        if (kind_ != kind::data_row)
            throw_invalid_argument();
        return data_row_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const empty_query_response& as_empty_query_response() const
    {
        if (kind_ != kind::empty_query_response)
            throw_invalid_argument();
        return empty_query_response_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const error_response& as_error_response() const
    {
        if (kind_ != kind::error_response)
            throw_invalid_argument();
        return error_response_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const negotiate_protocol_version& as_negotiate_protocol_version() const
    {
        if (kind_ != kind::negotiate_protocol_version)
            throw_invalid_argument();
        return negotiate_protocol_version_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const no_data& as_no_data() const
    {
        if (kind_ != kind::no_data)
            throw_invalid_argument();
        return no_data_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const notice_response& as_notice_response() const
    {
        if (kind_ != kind::notice_response)
            throw_invalid_argument();
        return notice_response_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const notification_response& as_notification_response() const
    {
        if (kind_ != kind::notification_response)
            throw_invalid_argument();
        return notification_response_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const parameter_description& as_parameter_description() const
    {
        if (kind_ != kind::parameter_description)
            throw_invalid_argument();
        return parameter_description_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const parameter_status& as_parameter_status() const
    {
        if (kind_ != kind::parameter_status)
            throw_invalid_argument();
        return parameter_status_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const parse_complete& as_parse_complete() const
    {
        if (kind_ != kind::parse_complete)
            throw_invalid_argument();
        return parse_complete_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const portal_suspended& as_portal_suspended() const
    {
        if (kind_ != kind::portal_suspended)
            throw_invalid_argument();
        return portal_suspended_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const ready_for_query& as_ready_for_query() const
    {
        if (kind_ != kind::ready_for_query)
            throw_invalid_argument();
        return ready_for_query_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const field_description& as_field_description() const
    {
        if (kind_ != kind::field_description)
            throw_invalid_argument();
        return field_description_;
    }
    /// Checked getters. Throw if the actual kind doesn't match.
    const row_description& as_row_description() const
    {
        if (kind_ != kind::row_description)
            throw_invalid_argument();
        return row_description_;
    }

private:
    kind kind_;
    union
    {
        unsigned char none_;
        authentication_ok authentication_ok_;
        authentication_kerberos_v5 authentication_kerberos_v5_;
        authentication_cleartext_password authentication_cleartext_password_;
        authentication_md5_password authentication_md5_password_;
        authentication_gss authentication_gss_;
        authentication_gss_continue authentication_gss_continue_;
        authentication_sspi authentication_sspi_;
        authentication_sasl authentication_sasl_;
        authentication_sasl_continue authentication_sasl_continue_;
        authentication_sasl_final authentication_sasl_final_;
        backend_key_data backend_key_data_;
        bind_complete bind_complete_;
        close_complete close_complete_;
        command_complete command_complete_;
        copy_data copy_data_;
        copy_done copy_done_;
        copy_fail copy_fail_;
        copy_in_response copy_in_response_;
        copy_out_response copy_out_response_;
        copy_both_response copy_both_response_;
        data_row data_row_;
        empty_query_response empty_query_response_;
        error_response error_response_;
        negotiate_protocol_version negotiate_protocol_version_;
        no_data no_data_;
        notice_response notice_response_;
        notification_response notification_response_;
        parameter_description parameter_description_;
        parameter_status parameter_status_;
        parse_complete parse_complete_;
        portal_suspended portal_suspended_;
        ready_for_query ready_for_query_;
        field_description field_description_;
        row_description row_description_;
    };
};

/// TODO: document
std::error_code parse_any_message(
    std::uint8_t message_type,
    std::span<const unsigned char> data,
    any_backend_message& to
);

}  // namespace protocol
}  // namespace nativepg

#endif
