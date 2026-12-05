//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_PROTOCOL_CONNECTION_STATE_HPP
#define NATIVEPG_PROTOCOL_CONNECTION_STATE_HPP

#include <cstdint>
#include <optional>
#include <vector>

#include "nativepg/encoding.hpp"
#include "nativepg/extended_error.hpp"
#include "nativepg/protocol/detail/read_buffer.hpp"
#include "nativepg/protocol/ready_for_query.hpp"

/// The nativepg namespace (this comment is required by MrDocs).
namespace nativepg {

/// The nativepg::protocol namespace (this comment is required by MrDocs).
namespace protocol {

class any_backend_message;

/// TODO: document
struct connection_state
{
    /// Write buffer for operations that require it (e.g. startup)
    std::vector<unsigned char> write_buffer{};

    /// Read buffer. TODO: make this configurable
    detail::read_buffer read_buffer{4096};

    /// The ID of the process that is managing our connection (aka connection ID)
    std::int32_t backend_process_id{};

    /// A key that can be used for cancellations
    std::int32_t backend_secret_key{};

    /// GUCs reported via ParameterStatus
    std::optional<bool> standard_conforming_strings{};

    /// GUCs reported via ParameterStatus
    std::optional<encoding> client_encoding{};

    /// Reported by the last ReadyForQuery we read
    transaction_status txn_status{transaction_status::idle};

    // TODO: this is safe for now, but is there any case where it may not be?

    diagnostics shared_diag{};

    /// Updates GUCs as required
    void update_tracked(const any_backend_message& msg);

    void reset_tracked()
    {
        standard_conforming_strings.reset();
        client_encoding.reset();
        txn_status = transaction_status::idle;
        backend_process_id = {};
        backend_secret_key = {};
        // shared_diag are transient by nature
    }

    void reset_buffers()
    {
        write_buffer.clear();
        read_buffer.reset();
    }

    void reset()
    {
        reset_tracked();
        reset_buffers();
    }
};

}  // namespace protocol
}  // namespace nativepg

#endif
