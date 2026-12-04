//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_CLIENT_ERRC_HPP
#define NATIVEPG_CLIENT_ERRC_HPP

#include <system_error>

/// The nativepg namespace (this comment is required by MrDocs).
namespace nativepg {

/// The client category
const std::error_category& get_client_category();

/// TODO: document
enum class client_errc : int
{
    /// An incomplete message was received from the server (indicates a deserialization error or
    /// packet mismatch).
    incomplete_message = 1,

    /// An unexpected value was found in a server-received message (indicates a deserialization
    /// error or packet mismatch).
    protocol_value_error,

    /// Unexpected extra bytes at the end of a message were received (indicates a deserialization
    /// error or packet mismatch).
    extra_bytes,

    /// You passed a collection whose size exceeds a protocol max
    value_too_big,

    /// Decoding base64 failed because of malformed input
    invalid_base64,

    /// Parsing a SCRAM message failed
    invalid_scram_message,  // TODO: rename these to start with scram_

    /// We found a mandatory SCRAM extension ('m'), which requires us to fail
    /// authentication in the current version
    mandatory_scram_extension_not_supported,

    /// We don't support any of the SCRAM authentication mechanisms that the server does.
    scram_mechanisms_unsupported,

    /// The server sent us a nonce that didn't match what we generated
    scram_invalid_nonce,

    /// The server signature check failed
    scram_invalid_server_signature,

    /// We got a message type that wasn't supposed to appear in the state we are.
    /// This is a protocol violation.
    unexpected_message,

    /// We expected a number of responses different to the one we got.
    /// Review that your request and response types match. This is a user error.
    incompatible_response_length,

    /// The response type is not compatible with the request that was sent to the server.
    /// Review that your request and response types match. This is a user error.
    incompatible_response_type,

    /// We got a NULL, but the C++ type where we're parsing into doesn't support NULLs
    unexpected_null,

    /// The fields returned by the query are not compatible with the C++ types we're parsing into
    incompatible_field_type,

    /// There was a field defined in a C++ type that wasn't present in the data returned by the query
    field_not_found,

    /// The number of fields returned by the query doesn't match the number of fields
    /// in the C++ type we're parsing into. Only relevant when matching fields by position.
    incompatible_row_length,

    /// We don't support this authentication method yet
    auth_kerberos_v5_unsupported,

    /// We don't support this authentication method yet
    auth_cleartext_password_unsupported,

    /// We don't support this authentication method yet
    auth_md5_password_unsupported,

    /// We don't support this authentication method yet
    auth_gss_unsupported,

    /// We don't support this authentication method yet
    auth_sspi_unsupported,

    /// Empty requests are not allowed
    empty_request,

    /// Requests must currently end with a sync. This restriction may be lifted in the future
    request_ends_without_sync,

    /// Request violates the restrictions when mixing the simple query and advanced query protocols.
    /// Currently, a request can mix both protocols only if all the advanced query protocol messages
    /// are separated from simple query messages by syncs (this is the default behavior unless you
    /// deactivated request autosync).
    request_mixes_simple_advanced_protocols,

    /// A pipeline step was skipped because of a previous error
    step_skipped,

    // TODO: I don't like this

    unknown_openssl_error,

    /// The server sent us a message in a multiplexed connection that couldn't be matched to any pending
    /// request
    unmatched_request,

    /// We need more input
    needs_more,

    /// There is a mismatch between the number of format codes
    /// and parameters passed to a bind message. Either use a single
    /// format code for all parameters, or the same number of codes than parameters.
    num_format_codes_mismatch,

    /// A serialization function tried to serialize a value,
    /// but the value is NULL. Mostly used as a sentinel by serialization
    /// functions to signal that a NULL should be serialized.
    serialize_null,

    /// An operation (e.g. escaping) was attempted on a connection using a character
    /// encoding that we don't support yet.
    unsupported_encoding,

    /// A string to be escaped contains a NULL byte (0x00). Strings containing NULL bytes
    /// are not supported by the wire protocol because they cause string truncation.
    null_byte,

    /// Another instance of the invoked async operation is already running.
    /// Both instances can't run in parallel (e.g. no two receive() operations in parallel)
    already_running,

    /// An operation was attempted on an object whose state doesn't match the state required by the operation
    /// (e.g. write_request but the request has already been written).
    invalid_state,

    // TODO: I don't love this
    /// The server accepted a COPY ... FROM STDIN statement and is now expecting copy data
    /// from us (i.e. it sent a CopyInResponse). This is not a failure: it signals that the
    /// client must now drive the copy_data/copy_done/copy_fail flow.
    copy_in,

    /// A request containing a COPY ... FROM STDIN issued through the extended query protocol
    /// has messages other than Flush or Sync after the Execute that started the copy.
    /// Such messages reach a backend that is already in copy-in mode, which desyncs the connection.
    copy_in_not_last,

    /// Exclusive mode is required to run this request (e.g. COPY ... FROM STDIN)
    /// Specify exclusivity::exclusive in prepare_request
    requires_exclusive,

    /// An operation that triggered Copy-in hasn't been properly completed.
    /// Might happen if write_copy_done() is called before all bytes passed to
    ///   write_some_data() are transferred, in the presence of partial writes.
    /// Or if an operation that triggers Copy-in is abandoned before completion.
    copy_incomplete_transfer,

    /// The operation requires an established connection.
    /// Call connect() before invoking this function.
    /// Can happen after a fatal error is encountered by the connection.
    not_connected,
};

/// Creates an \ref error_code from a \ref client_errc.
inline std::error_code make_error_code(client_errc error)
{
    return std::error_code(static_cast<int>(error), get_client_category());
}

}  // namespace nativepg

template <>
struct std::is_error_code_enum<nativepg::client_errc> : true_type
{
};

#endif
